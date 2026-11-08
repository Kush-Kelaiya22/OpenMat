#include "media_export.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <GLFW/glfw3.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

namespace openmat::ide {

namespace {

void writeUint32LE(std::ofstream& file, uint32_t val) {
  uint8_t bytes[4] = {
      static_cast<uint8_t>(val & 0xFF),
      static_cast<uint8_t>((val >> 8) & 0xFF),
      static_cast<uint8_t>((val >> 16) & 0xFF),
      static_cast<uint8_t>((val >> 24) & 0xFF)
  };
  file.write(reinterpret_cast<const char*>(bytes), 4);
}

void writeUint16LE(std::ofstream& file, uint16_t val) {
  uint8_t bytes[2] = {
      static_cast<uint8_t>(val & 0xFF),
      static_cast<uint8_t>((val >> 8) & 0xFF)
  };
  file.write(reinterpret_cast<const char*>(bytes), 2);
}

} // namespace

bool saveFramebufferToImage(const std::string& filepath,
                           float screenX, float screenY,
                           float width, float height,
                           int windowHeight,
                           float framebufferScaleX,
                           float framebufferScaleY) {
  int glX = static_cast<int>(std::max(0.0f, screenX * framebufferScaleX));
  int glY = static_cast<int>(std::max(0.0f, (static_cast<float>(windowHeight) - (screenY + height)) * framebufferScaleY));
  int glW = static_cast<int>(width * framebufferScaleX);
  int glH = static_cast<int>(height * framebufferScaleY);

  if (glW <= 0 || glH <= 0) {
    return false;
  }

  // Ensure width and height are reasonably bounded
  std::vector<uint8_t> rawPixels(glW * glH * 4);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(glX, glY, glW, glH, GL_RGBA, GL_UNSIGNED_BYTE, rawPixels.data());

  // Vertically flip from OpenGL lower-left origin to standard top-to-bottom
  std::vector<uint8_t> flipped(glW * glH * 4);
  for (int r = 0; r < glH; ++r) {
    int srcRow = r;
    int dstRow = glH - 1 - r;
    std::memcpy(&flipped[dstRow * glW * 4], &rawPixels[srcRow * glW * 4], glW * 4);
  }

  std::string lowerPath = filepath;
  std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(), ::tolower);

  if (lowerPath.ends_with(".bmp")) {
    return stbi_write_bmp(filepath.c_str(), glW, glH, 4, flipped.data()) != 0;
  } else if (lowerPath.ends_with(".jpg") || lowerPath.ends_with(".jpeg")) {
    return stbi_write_jpg(filepath.c_str(), glW, glH, 4, flipped.data(), 95) != 0;
  } else {
    // Default to PNG
    return stbi_write_png(filepath.c_str(), glW, glH, 4, flipped.data(), glW * 4) != 0;
  }
}

bool saveRgbaToPng(const std::string& filepath, int width, int height, const uint8_t* rgbaData) {
  if (width <= 0 || height <= 0 || !rgbaData) return false;
  return stbi_write_png(filepath.c_str(), width, height, 4, rgbaData, width * 4) != 0;
}

bool saveRgbToBmp(const std::string& filepath, int width, int height, const uint8_t* rgbData) {
  if (width <= 0 || height <= 0 || !rgbData) return false;
  return stbi_write_bmp(filepath.c_str(), width, height, 3, rgbData) != 0;
}

AviVideoWriter::AviVideoWriter() = default;

AviVideoWriter::~AviVideoWriter() {
  close();
}

void AviVideoWriter::write32(uint32_t val) {
  writeUint32LE(file_, val);
}

void AviVideoWriter::write16(uint16_t val) {
  writeUint16LE(file_, val);
}

void AviVideoWriter::write4CC(const char* fcc) {
  file_.write(fcc, 4);
}

bool AviVideoWriter::open(const std::string& filepath, int width, int height, int fps) {
  close();

  // Width and height should be even dimensions for standard video compatibility
  width_ = width & ~1;
  height_ = height & ~1;
  fps_ = (fps > 0) ? fps : 30;
  filepath_ = filepath;
  frameCount_ = 0;
  indexEntries_.clear();

  if (width_ <= 0 || height_ <= 0) return false;

  file_.open(filepath, std::ios::binary);
  if (!file_.is_open()) return false;

  int rowStride = (width_ * 3 + 3) & ~3;
  uint32_t frameBytes = static_cast<uint32_t>(rowStride * height_);
  frameBuffer_.assign(frameBytes, 0);

  // 1. RIFF chunk header
  write4CC("RIFF");
  riffSizePos_ = file_.tellp();
  write32(0); // placeholder for RIFF total size
  write4CC("AVI ");

  // 2. 'hdrl' list chunk
  write4CC("LIST");
  uint32_t hdrlSize = 4 + (8 + 56) + (12 + (8 + 56) + (8 + 40));
  write32(hdrlSize);
  write4CC("hdrl");

  // 'avih' chunk (AVIMAINHEADER)
  write4CC("avih");
  write32(56);
  write32(fps_ > 0 ? (1000000 / fps_) : 33333); // dwMicroSecPerFrame
  write32(frameBytes * fps_);                    // dwMaxBytesPerSec
  write32(0);                                    // dwPaddingGranularity
  write32(0x10);                                 // dwFlags: AVIF_HASINDEX
  avihFramesPos_ = file_.tellp();
  write32(0);                                    // dwTotalFrames (placeholder)
  write32(0);                                    // dwInitialFrames
  write32(1);                                    // dwStreams
  write32(frameBytes);                           // dwSuggestedBufferSize
  write32(static_cast<uint32_t>(width_));        // dwWidth
  write32(static_cast<uint32_t>(height_));       // dwHeight
  write32(0); write32(0); write32(0); write32(0); // dwReserved[4]

  // 'strl' list chunk (Stream header)
  write4CC("LIST");
  uint32_t strlSize = 4 + (8 + 56) + (8 + 40);
  write32(strlSize);
  write4CC("strl");

  // 'strh' chunk (AVISTREAMHEADER)
  write4CC("strh");
  write32(56);
  write4CC("vids");
  write4CC("DIB ");                              // Uncompressed 24-bit DIB
  write32(0);                                    // dwFlags
  write16(0); write16(0);                        // wPriority, wLanguage
  write32(0);                                    // dwInitialFrames
  write32(1);                                    // dwScale
  write32(static_cast<uint32_t>(fps_));          // dwRate
  write32(0);                                    // dwStart
  strhLengthPos_ = file_.tellp();
  write32(0);                                    // dwLength (placeholder)
  write32(frameBytes);                           // dwSuggestedBufferSize
  write32(0xFFFFFFFF);                           // dwQuality
  write32(frameBytes);                           // dwSampleSize
  write16(0); write16(0);
  write16(static_cast<uint16_t>(width_));
  write16(static_cast<uint16_t>(height_));

  // 'strf' chunk (BITMAPINFOHEADER)
  write4CC("strf");
  write32(40);
  write32(40);                                   // biSize
  write32(static_cast<uint32_t>(width_));        // biWidth
  write32(static_cast<uint32_t>(height_));       // biHeight
  write16(1);                                    // biPlanes
  write16(24);                                   // biBitCount (24-bit BGR)
  write32(0);                                    // biCompression = BI_RGB
  write32(frameBytes);                           // biSizeImage
  write32(0); write32(0); write32(0); write32(0); // PelsPerMeter, ClrUsed, ClrImportant

  // 3. 'movi' list chunk (data frames)
  write4CC("LIST");
  moviSizePos_ = file_.tellp();
  write32(0); // placeholder for movi list size
  write4CC("movi");
  moviListPos_ = file_.tellp();

  isOpen_ = true;
  return true;
}

bool AviVideoWriter::addFrame(const uint8_t* rgbaData) {
  if (!isOpen_ || !rgbaData || !file_.is_open()) return false;

  int rowStride = (width_ * 3 + 3) & ~3;
  uint32_t frameBytes = static_cast<uint32_t>(rowStride * height_);

  // DIB format expects bottom-to-top rows with BGR byte ordering
  for (int y = 0; y < height_; ++y) {
    // Invert row index: row 0 in DIB is bottom row of the image
    int srcRow = height_ - 1 - y;
    const uint8_t* src = rgbaData + srcRow * width_ * 4;
    uint8_t* dst = frameBuffer_.data() + y * rowStride;
    for (int x = 0; x < width_; ++x) {
      dst[x * 3 + 0] = src[x * 4 + 2]; // B
      dst[x * 3 + 1] = src[x * 4 + 1]; // G
      dst[x * 3 + 2] = src[x * 4 + 0]; // R
    }
  }

  uint32_t offset = static_cast<uint32_t>(file_.tellp() - moviListPos_);

  write4CC("00db");
  write32(frameBytes);
  file_.write(reinterpret_cast<const char*>(frameBuffer_.data()), frameBytes);

  // If frame size is odd, add 1-byte alignment pad
  if (frameBytes & 1) {
    char pad = 0;
    file_.write(&pad, 1);
  }

  IndexEntry entry;
  entry.ckid[0] = '0'; entry.ckid[1] = '0'; entry.ckid[2] = 'd'; entry.ckid[3] = 'b';
  entry.flags = 0x10; // AVIIF_KEYFRAME
  entry.offset = offset;
  entry.length = frameBytes;
  indexEntries_.push_back(entry);

  frameCount_++;
  return true;
}

bool AviVideoWriter::addFrameFromFramebuffer(float screenX, float screenY, float width, float height,
                                            int windowHeight, float scaleX, float scaleY) {
  if (!isOpen_) return false;

  int glX = static_cast<int>(std::max(0.0f, screenX * scaleX));
  int glY = static_cast<int>(std::max(0.0f, (static_cast<float>(windowHeight) - (screenY + height)) * scaleY));
  int glW = static_cast<int>(width * scaleX);
  int glH = static_cast<int>(height * scaleY);

  if (glW <= 0 || glH <= 0) return false;

  std::vector<uint8_t> rawPixels(glW * glH * 4);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(glX, glY, glW, glH, GL_RGBA, GL_UNSIGNED_BYTE, rawPixels.data());

  // Resample or crop to target writer dimensions if dimensions differ
  if (glW == width_ && glH == height_) {
    // OpenGL reads bottom-to-top natively, which directly matches DIB bottom-to-top layout!
    int rowStride = (width_ * 3 + 3) & ~3;
    uint32_t frameBytes = static_cast<uint32_t>(rowStride * height_);

    for (int y = 0; y < height_; ++y) {
      const uint8_t* src = rawPixels.data() + y * width_ * 4;
      uint8_t* dst = frameBuffer_.data() + y * rowStride;
      for (int x = 0; x < width_; ++x) {
        dst[x * 3 + 0] = src[x * 4 + 2]; // B
        dst[x * 3 + 1] = src[x * 4 + 1]; // G
        dst[x * 3 + 2] = src[x * 4 + 0]; // R
      }
    }

    uint32_t offset = static_cast<uint32_t>(file_.tellp() - moviListPos_);
    write4CC("00db");
    write32(frameBytes);
    file_.write(reinterpret_cast<const char*>(frameBuffer_.data()), frameBytes);
    if (frameBytes & 1) {
      char pad = 0;
      file_.write(&pad, 1);
    }

    IndexEntry entry;
    entry.ckid[0] = '0'; entry.ckid[1] = '0'; entry.ckid[2] = 'd'; entry.ckid[3] = 'b';
    entry.flags = 0x10;
    entry.offset = offset;
    entry.length = frameBytes;
    indexEntries_.push_back(entry);

    frameCount_++;
    return true;
  } else {
    // Bilinear or nearest-neighbor resize into top-to-bottom RGBA then call addFrame
    std::vector<uint8_t> resized(width_ * height_ * 4);
    for (int y = 0; y < height_; ++y) {
      int srcY = glH - 1 - (y * glH / height_);
      for (int x = 0; x < width_; ++x) {
        int srcX = x * glW / width_;
        const uint8_t* s = rawPixels.data() + (srcY * glW + srcX) * 4;
        uint8_t* d = resized.data() + (y * width_ + x) * 4;
        d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
      }
    }
    return addFrame(resized.data());
  }
}

bool AviVideoWriter::close() {
  if (!isOpen_ || !file_.is_open()) {
    isOpen_ = false;
    return false;
  }

  // 4. Write 'idx1' index chunk
  std::streampos moviEndPos = file_.tellp();
  write4CC("idx1");
  write32(static_cast<uint32_t>(indexEntries_.size() * 16));
  for (const auto& entry : indexEntries_) {
    file_.write(entry.ckid, 4);
    write32(entry.flags);
    write32(entry.offset);
    write32(entry.length);
  }

  // Compute total file size
  uint32_t totalFileSize = static_cast<uint32_t>(file_.tellp());

  // 5. Seek back and update all placeholder sizes
  file_.seekp(riffSizePos_);
  write32(totalFileSize - 8);

  file_.seekp(moviSizePos_);
  write32(static_cast<uint32_t>(moviEndPos - moviListPos_ + 4));

  file_.seekp(avihFramesPos_);
  write32(static_cast<uint32_t>(frameCount_));

  file_.seekp(strhLengthPos_);
  write32(static_cast<uint32_t>(frameCount_));

  file_.close();
  isOpen_ = false;
  return true;
}

// MediaRecorderState Implementation
bool MediaRecorderState::startLiveRecording(const std::string& filepath, int width, int height, int fps) {
  if (writer_.open(filepath, width, height, fps)) {
    mode_ = Mode::LiveRecording;
    currentPath_ = filepath;
    fps_ = fps;
    setStatusMessage("Recording started: " + filepath);
    return true;
  }
  return false;
}

bool MediaRecorderState::startTurntable(const std::string& filepath, int width, int height, int totalFrames, int fps) {
  if (writer_.open(filepath, width, height, fps)) {
    mode_ = Mode::TurntableRecording;
    currentPath_ = filepath;
    targetFrames_ = totalFrames;
    fps_ = fps;
    setStatusMessage("Generating 360 Turntable Video...");
    return true;
  }
  return false;
}

bool MediaRecorderState::startSweep(const std::string& filepath, int width, int height, int totalFrames, int fps) {
  if (writer_.open(filepath, width, height, fps)) {
    mode_ = Mode::SweepRecording;
    currentPath_ = filepath;
    targetFrames_ = totalFrames;
    fps_ = fps;
    setStatusMessage("Generating 2D Animation Video...");
    return true;
  }
  return false;
}

bool MediaRecorderState::captureFrame(float screenX, float screenY, float width, float height,
                                     int windowHeight, float scaleX, float scaleY) {
  if (!isRecording()) return false;

  bool ok = writer_.addFrameFromFramebuffer(screenX, screenY, width, height, windowHeight, scaleX, scaleY);
  if (ok && (mode_ == Mode::TurntableRecording || mode_ == Mode::SweepRecording)) {
    if (writer_.frameCount() >= targetFrames_) {
      stop();
    }
  }
  return ok;
}

void MediaRecorderState::stop() {
  if (!isRecording()) return;

  int count = writer_.frameCount();
  float secs = writer_.durationSeconds();
  writer_.close();
  lastSavedPath_ = currentPath_;
  mode_ = Mode::Idle;

  char buf[256];
  std::snprintf(buf, sizeof(buf), "Saved video: %s (%d frames, %.1fs)", lastSavedPath_.c_str(), count, secs);
  setStatusMessage(buf);
}

void MediaRecorderState::setStatusMessage(const std::string& msg) {
  statusMessage_ = msg;
  statusTime_ = std::chrono::steady_clock::now();
}

void MediaRecorderState::updateStatusFade() {
  if (!statusMessage_.empty()) {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - statusTime_).count();
    if (elapsed > 5) {
      statusMessage_.clear();
    }
  }
}

} // namespace openmat::ide
