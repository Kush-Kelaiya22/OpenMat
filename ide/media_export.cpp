#include "media_export.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <GLFW/glfw3.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#endif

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

void jpegWriteCallback(void* context, void* data, int size) {
  auto* buffer = static_cast<std::vector<uint8_t>*>(context);
  const uint8_t* bytes = static_cast<const uint8_t*>(data);
  buffer->insert(buffer->end(), bytes, bytes + size);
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

bool isFfmpegAvailable() {
  static int cached = -1;
  if (cached == -1) {
#ifdef _WIN32
    cached = (std::system("ffmpeg -version >nul 2>&1") == 0) ? 1 : 0;
#else
    cached = (std::system("ffmpeg -version >/dev/null 2>&1") == 0) ? 1 : 0;
#endif
  }
  return cached == 1;
}

bool saveRgbaToPng(const std::string& filepath, int width, int height, const uint8_t* rgbaData) {
  if (width <= 0 || height <= 0 || !rgbaData) return false;
  if (isFfmpegAvailable()) {
    std::ostringstream cmd;
    cmd << "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s "
        << width << "x" << height << " -i - \"" << filepath << "\"";
#ifdef _WIN32
    FILE* pipe = _popen(cmd.str().c_str(), "wb");
#else
    FILE* pipe = popen(cmd.str().c_str(), "w");
#endif
    if (pipe) {
      size_t bytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
      size_t written = std::fwrite(rgbaData, 1, bytes, pipe);
#ifdef _WIN32
      int rc = _pclose(pipe);
#else
      int rc = pclose(pipe);
#endif
      if (written == bytes && rc == 0) return true;
    }
  }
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

  // Width and height must be even dimensions for standard video compatibility
  width_ = width & ~1;
  height_ = height & ~1;
  fps_ = (fps > 0) ? fps : 30;
  filepath_ = filepath;
  frameCount_ = 0;
  indexEntries_.clear();

  if (width_ <= 0 || height_ <= 0) return false;

  file_.open(filepath, std::ios::binary);
  if (!file_.is_open()) return false;

  uint32_t maxFrameBytes = static_cast<uint32_t>(width_ * height_ * 3);
  frameBuffer_.assign(maxFrameBytes, 0);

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
  write32(maxFrameBytes * fps_ / 10);            // dwMaxBytesPerSec estimate
  write32(0);                                    // dwPaddingGranularity
  write32(0x10);                                 // dwFlags: AVIF_HASINDEX
  avihFramesPos_ = file_.tellp();
  write32(0);                                    // dwTotalFrames (placeholder)
  write32(0);                                    // dwInitialFrames
  write32(1);                                    // dwStreams
  write32(maxFrameBytes);                        // dwSuggestedBufferSize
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
  write4CC("MJPG");                              // Motion JPEG Compressed (Universal, high quality, tiny file size)
  write32(0);                                    // dwFlags
  write16(0); write16(0);                        // wPriority, wLanguage
  write32(0);                                    // dwInitialFrames
  write32(1);                                    // dwScale
  write32(static_cast<uint32_t>(fps_));          // dwRate
  write32(0);                                    // dwStart
  strhLengthPos_ = file_.tellp();
  write32(0);                                    // dwLength (placeholder)
  write32(maxFrameBytes);                        // dwSuggestedBufferSize
  write32(9200);                                 // dwQuality (92% quality: high-fidelity compression)
  write32(0);                                    // dwSampleSize (0 for variable-size compressed frames)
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
  write16(24);                                   // biBitCount (24-bit RGB)
  write4CC("MJPG");                              // biCompression = MJPG (0x47504A4D)
  write32(maxFrameBytes);                        // biSizeImage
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

  frameBuffer_.resize(width_ * height_ * 3);
  for (int i = 0; i < width_ * height_; ++i) {
    frameBuffer_[i * 3 + 0] = rgbaData[i * 4 + 0]; // R
    frameBuffer_[i * 3 + 1] = rgbaData[i * 4 + 1]; // G
    frameBuffer_[i * 3 + 2] = rgbaData[i * 4 + 2]; // B
  }

  compressedBuffer_.clear();
  compressedBuffer_.reserve(65536);
  stbi_write_jpg_to_func(jpegWriteCallback, &compressedBuffer_, width_, height_, 3, frameBuffer_.data(), 90);

  if (compressedBuffer_.empty()) return false;

  uint32_t offset = static_cast<uint32_t>(file_.tellp() - moviListPos_);
  uint32_t frameBytes = static_cast<uint32_t>(compressedBuffer_.size());

  write4CC("00dc");
  write32(frameBytes);
  file_.write(reinterpret_cast<const char*>(compressedBuffer_.data()), frameBytes);

  // If frame size is odd, add 1-byte alignment pad
  if (frameBytes & 1) {
    char pad = 0;
    file_.write(&pad, 1);
  }

  IndexEntry entry;
  entry.ckid[0] = '0'; entry.ckid[1] = '0'; entry.ckid[2] = 'd'; entry.ckid[3] = 'c';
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

  // Convert OpenGL buffer (bottom-to-top RGBA) to video buffer (top-to-bottom RGB)
  // exactly preserving original Red, Green, and Blue color channels
  frameBuffer_.resize(width_ * height_ * 3);

  for (int y = 0; y < height_; ++y) {
    int srcY = glH - 1 - (y * glH / height_);
    for (int x = 0; x < width_; ++x) {
      int srcX = x * glW / width_;
      const uint8_t* src = rawPixels.data() + (srcY * glW + srcX) * 4;
      uint8_t* dst = frameBuffer_.data() + (y * width_ + x) * 3;
      dst[0] = src[0]; // R
      dst[1] = src[1]; // G
      dst[2] = src[2]; // B
    }
  }

  compressedBuffer_.clear();
  compressedBuffer_.reserve(65536);
  stbi_write_jpg_to_func(jpegWriteCallback, &compressedBuffer_, width_, height_, 3, frameBuffer_.data(), 90);

  if (compressedBuffer_.empty()) return false;

  uint32_t offset = static_cast<uint32_t>(file_.tellp() - moviListPos_);
  uint32_t frameBytes = static_cast<uint32_t>(compressedBuffer_.size());

  write4CC("00dc");
  write32(frameBytes);
  file_.write(reinterpret_cast<const char*>(compressedBuffer_.data()), frameBytes);

  if (frameBytes & 1) {
    char pad = 0;
    file_.write(&pad, 1);
  }

  IndexEntry entry;
  entry.ckid[0] = '0'; entry.ckid[1] = '0'; entry.ckid[2] = 'd'; entry.ckid[3] = 'c';
  entry.flags = 0x10; // AVIIF_KEYFRAME
  entry.offset = offset;
  entry.length = frameBytes;
  indexEntries_.push_back(entry);

  frameCount_++;
  return true;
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

// =============================================================================
// VideoWriter Implementation (H.264 MP4 via Media Foundation & AVI Fallback)
// =============================================================================

struct VideoWriter::Impl {
  std::string filepath;
  int width = 0;
  int height = 0;
  int fps = 30;
  int frameCount = 0;
  bool isOpen = false;
  bool isMp4 = false;

  AviVideoWriter aviWriter;
  FILE* ffmpegPipe = nullptr;
  bool usingFfmpeg = false;

#ifdef _WIN32
  IMFSinkWriter* sinkWriter = nullptr;
  DWORD streamIndex = 0;
  int encWidth = 0;
  int encHeight = 0;
  std::vector<uint8_t> nv12Buffer;
#endif

  bool open(const std::string& path, int w, int h, int f) {
    close();
    filepath = path;
    width = w;
    height = h;
    fps = f > 0 ? f : 30;
    frameCount = 0;

    std::string lower = path;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    if (isFfmpegAvailable() && (lower.ends_with(".mp4") || lower.ends_with(".mkv") || lower.ends_with(".mov"))) {
      int ew = std::max(16, (w / 2) * 2);
      int eh = std::max(16, (h / 2) * 2);
      std::ostringstream cmd;
      cmd << "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s "
          << w << "x" << h << " -r " << fps
          << " -i - -vf \"scale=" << ew << ":" << eh << "\" "
          << "-c:v libx264 -pix_fmt yuv420p -crf 18 -preset fast -movflags +faststart \""
          << path << "\"";
#ifdef _WIN32
      ffmpegPipe = _popen(cmd.str().c_str(), "wb");
#else
      ffmpegPipe = popen(cmd.str().c_str(), "w");
#endif
      if (ffmpegPipe) {
        usingFfmpeg = true;
        isMp4 = true;
        isOpen = true;
        return true;
      }
    }

#ifdef _WIN32
    if (lower.ends_with(".mp4") || !lower.ends_with(".avi")) {
      CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
      HRESULT hrMf = MFStartup(MF_VERSION);
      if (SUCCEEDED(hrMf)) {
        encWidth = (w / 2) * 2;
        encHeight = (h / 2) * 2;
        if (encWidth < 16) encWidth = 16;
        if (encHeight < 16) encHeight = 16;

        std::wstring wpath(path.begin(), path.end());
        IMFAttributes* pAttr = nullptr;
        MFCreateAttributes(&pAttr, 2);
        if (pAttr) {
          pAttr->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
          pAttr->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE);
        }
        HRESULT hr = MFCreateSinkWriterFromURL(wpath.c_str(), NULL, pAttr, &sinkWriter);
        if (pAttr) pAttr->Release();

        if (SUCCEEDED(hr) && sinkWriter) {
          IMFMediaType* pMediaTypeOut = nullptr;
          MFCreateMediaType(&pMediaTypeOut);
          pMediaTypeOut->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
          pMediaTypeOut->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
          pMediaTypeOut->SetUINT32(MF_MT_AVG_BITRATE, 4000000);
          pMediaTypeOut->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
          MFSetAttributeSize(pMediaTypeOut, MF_MT_FRAME_SIZE, encWidth, encHeight);
          MFSetAttributeRatio(pMediaTypeOut, MF_MT_FRAME_RATE, fps, 1);
          MFSetAttributeRatio(pMediaTypeOut, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
          hr = sinkWriter->AddStream(pMediaTypeOut, &streamIndex);
          pMediaTypeOut->Release();

          if (SUCCEEDED(hr)) {
            IMFMediaType* pMediaTypeIn = nullptr;
            MFCreateMediaType(&pMediaTypeIn);
            pMediaTypeIn->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
            pMediaTypeIn->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
            pMediaTypeIn->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
            MFSetAttributeSize(pMediaTypeIn, MF_MT_FRAME_SIZE, encWidth, encHeight);
            MFSetAttributeRatio(pMediaTypeIn, MF_MT_FRAME_RATE, fps, 1);
            MFSetAttributeRatio(pMediaTypeIn, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
            hr = sinkWriter->SetInputMediaType(streamIndex, pMediaTypeIn, NULL);
            pMediaTypeIn->Release();

            if (SUCCEEDED(hr)) {
              hr = sinkWriter->BeginWriting();
              if (SUCCEEDED(hr)) {
                isMp4 = true;
                isOpen = true;
                nv12Buffer.resize(encWidth * encHeight * 3 / 2);
                return true;
              }
            }
          }
          if (sinkWriter) {
            sinkWriter->Release();
            sinkWriter = nullptr;
          }
        }
        MFShutdown();
      }
    }
#endif

    // Fallback to AVI
    isMp4 = false;
    isOpen = aviWriter.open(path, w, h, f);
    return isOpen;
  }

  bool addFrame(const uint8_t* rgbaData) {
    if (!isOpen) return false;

    if (usingFfmpeg && ffmpegPipe) {
      size_t bytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
      size_t written = std::fwrite(rgbaData, 1, bytes, ffmpegPipe);
      if (written == bytes) {
        frameCount++;
        return true;
      }
      return false;
    }

#ifdef _WIN32
    if (isMp4 && sinkWriter) {
      // Convert RGBA to NV12
      size_t yPlaneSize = encWidth * encHeight;
      uint8_t* yDst = nv12Buffer.data();
      uint8_t* uvDst = nv12Buffer.data() + yPlaneSize;

      for (int r = 0; r < encHeight; ++r) {
        int srcY = std::min(r, height - 1);
        for (int c = 0; c < encWidth; ++c) {
          int srcX = std::min(c, width - 1);
          size_t srcIdx = (srcY * width + srcX) * 4;
          int red   = rgbaData[srcIdx + 0];
          int green = rgbaData[srcIdx + 1];
          int blue  = rgbaData[srcIdx + 2];

          int yVal = ((66 * red + 129 * green + 25 * blue + 128) >> 8) + 16;
          yDst[r * encWidth + c] = static_cast<uint8_t>(std::clamp(yVal, 0, 255));

          if ((r % 2 == 0) && (c % 2 == 0)) {
            int uVal = ((-38 * red - 74 * green + 112 * blue + 128) >> 8) + 128;
            int vVal = ((112 * red - 94 * green - 18 * blue + 128) >> 8) + 128;
            size_t uvIdx = (r / 2) * encWidth + c;
            uvDst[uvIdx + 0] = static_cast<uint8_t>(std::clamp(uVal, 0, 255));
            uvDst[uvIdx + 1] = static_cast<uint8_t>(std::clamp(vVal, 0, 255));
          }
        }
      }

      IMFMediaBuffer* pBuffer = nullptr;
      HRESULT hr = MFCreateMemoryBuffer(static_cast<DWORD>(nv12Buffer.size()), &pBuffer);
      if (FAILED(hr) || !pBuffer) return false;

      BYTE* pData = nullptr;
      hr = pBuffer->Lock(&pData, NULL, NULL);
      if (SUCCEEDED(hr)) {
        std::memcpy(pData, nv12Buffer.data(), nv12Buffer.size());
        pBuffer->Unlock();
        pBuffer->SetCurrentLength(static_cast<DWORD>(nv12Buffer.size()));

        IMFSample* pSample = nullptr;
        hr = MFCreateSample(&pSample);
        if (SUCCEEDED(hr) && pSample) {
          pSample->AddBuffer(pBuffer);
          LONGLONG duration = 10000000LL / fps;
          LONGLONG timestamp = static_cast<LONGLONG>(frameCount) * duration;
          pSample->SetSampleTime(timestamp);
          pSample->SetSampleDuration(duration);

          hr = sinkWriter->WriteSample(streamIndex, pSample);
          pSample->Release();
        }
      }
      pBuffer->Release();

      if (SUCCEEDED(hr)) {
        frameCount++;
        return true;
      }
      return false;
    }
#endif

    bool ok = aviWriter.addFrame(rgbaData);
    if (ok) frameCount = aviWriter.frameCount();
    return ok;
  }

  bool addFrameFromFramebuffer(float screenX, float screenY, float w, float h,
                               int windowHeight, float scaleX, float scaleY) {
    if (!isOpen) return false;

    int glX = static_cast<int>(std::max(0.0f, screenX * scaleX));
    int glY = static_cast<int>(std::max(0.0f, (static_cast<float>(windowHeight) - (screenY + h)) * scaleY));
    int glW = static_cast<int>(w * scaleX);
    int glH = static_cast<int>(h * scaleY);

    if (glW <= 0 || glH <= 0) return false;

    std::vector<uint8_t> rawPixels(glW * glH * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(glX, glY, glW, glH, GL_RGBA, GL_UNSIGNED_BYTE, rawPixels.data());

    std::vector<uint8_t> flipped(glW * glH * 4);
    for (int r = 0; r < glH; ++r) {
      int srcRow = r;
      int dstRow = glH - 1 - r;
      std::memcpy(&flipped[dstRow * glW * 4], &rawPixels[srcRow * glW * 4], glW * 4);
    }

    return addFrame(flipped.data());
  }

  bool close() {
    if (!isOpen) return false;
    isOpen = false;

    if (usingFfmpeg && ffmpegPipe) {
#ifdef _WIN32
      int rc = _pclose(ffmpegPipe);
#else
      int rc = pclose(ffmpegPipe);
#endif
      ffmpegPipe = nullptr;
      usingFfmpeg = false;
      isMp4 = false;
      return rc == 0;
    }

#ifdef _WIN32
    if (isMp4 && sinkWriter) {
      sinkWriter->Finalize();
      sinkWriter->Release();
      sinkWriter = nullptr;
      MFShutdown();
      isMp4 = false;
      return true;
    }
#endif

    bool ok = aviWriter.close();
    isMp4 = false;
    return ok;
  }
};

VideoWriter::VideoWriter() : impl_(std::make_unique<Impl>()) {}
VideoWriter::~VideoWriter() = default;

bool VideoWriter::open(const std::string& filepath, int width, int height, int fps) {
  return impl_->open(filepath, width, height, fps);
}
bool VideoWriter::addFrame(const uint8_t* rgbaData) {
  return impl_->addFrame(rgbaData);
}
bool VideoWriter::addFrameFromFramebuffer(float screenX, float screenY, float width, float height,
                                         int windowHeight, float scaleX, float scaleY) {
  return impl_->addFrameFromFramebuffer(screenX, screenY, width, height, windowHeight, scaleX, scaleY);
}
bool VideoWriter::close() {
  return impl_->close();
}
bool VideoWriter::isOpen() const { return impl_->isOpen; }
int VideoWriter::frameCount() const { return impl_->isMp4 ? impl_->frameCount : impl_->aviWriter.frameCount(); }
int VideoWriter::width() const { return impl_->width; }
int VideoWriter::height() const { return impl_->height; }
int VideoWriter::fps() const { return impl_->fps; }
float VideoWriter::durationSeconds() const {
  return impl_->fps > 0 ? static_cast<float>(frameCount()) / static_cast<float>(impl_->fps) : 0.0f;
}
const std::string& VideoWriter::filepath() const { return impl_->filepath; }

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
