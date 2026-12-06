#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <fstream>
#include <chrono>
#include <memory>

namespace openmat::ide {

// 0. Check if FFmpeg CLI is available on system PATH
bool isFfmpegAvailable();

// 1. Capture screen rectangle from current OpenGL framebuffer and save to image (PNG, BMP)
bool saveFramebufferToImage(const std::string& filepath,
                           float screenX, float screenY,
                           float width, float height,
                           int windowHeight,
                           float framebufferScaleX = 1.0f,
                           float framebufferScaleY = 1.0f);

// 2. Direct pixel array save functions
bool saveRgbaToPng(const std::string& filepath, int width, int height, const uint8_t* rgbaData);
bool saveRgbToBmp(const std::string& filepath, int width, int height, const uint8_t* rgbData);

// 3. RIFF AVI Video Writer (Uncompressed 24-bit BGR DIB, universally playable on all media players)
class AviVideoWriter {
public:
  AviVideoWriter();
  ~AviVideoWriter();

  bool open(const std::string& filepath, int width, int height, int fps = 30);
  bool addFrame(const uint8_t* rgbaData); // Expects width * height * 4 RGBA bytes (top-to-bottom)
  bool addFrameFromFramebuffer(float screenX, float screenY, float width, float height,
                               int windowHeight, float scaleX = 1.0f, float scaleY = 1.0f);
  bool close();

  bool isOpen() const { return isOpen_; }
  int frameCount() const { return frameCount_; }
  int width() const { return width_; }
  int height() const { return height_; }
  int fps() const { return fps_; }
  float durationSeconds() const { return fps_ > 0 ? static_cast<float>(frameCount_) / static_cast<float>(fps_) : 0.0f; }
  const std::string& filepath() const { return filepath_; }

private:
  void write32(uint32_t val);
  void write16(uint16_t val);
  void write4CC(const char* fcc);

  std::string filepath_;
  int width_ = 0;
  int height_ = 0;
  int fps_ = 30;
  int frameCount_ = 0;
  bool isOpen_ = false;

  std::ofstream file_;
  std::streampos riffSizePos_ = 0;
  std::streampos avihFramesPos_ = 0;
  std::streampos strhLengthPos_ = 0;
  std::streampos moviSizePos_ = 0;
  std::streampos moviListPos_ = 0;

  struct IndexEntry {
    char ckid[4];
    uint32_t flags;
    uint32_t offset;
    uint32_t length;
  };
  std::vector<IndexEntry> indexEntries_;
  std::vector<uint8_t> frameBuffer_;      // RGB pixel buffer
  std::vector<uint8_t> compressedBuffer_; // MJPEG compressed frame buffer
};

// 4. Universal Video Writer (Native H.264 MP4 on Windows via Media Foundation, or AVI MJPEG)
class VideoWriter {
public:
  VideoWriter();
  ~VideoWriter();

  bool open(const std::string& filepath, int width, int height, int fps = 30);
  bool addFrame(const uint8_t* rgbaData); // Expects width * height * 4 RGBA bytes
  bool addFrameFromFramebuffer(float screenX, float screenY, float width, float height,
                               int windowHeight, float scaleX = 1.0f, float scaleY = 1.0f);
  bool close();

  bool isOpen() const;
  int frameCount() const;
  int width() const;
  int height() const;
  int fps() const;
  float durationSeconds() const;
  const std::string& filepath() const;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

// 5. Video Recording State Manager for interactive recording & programmed sequences
class MediaRecorderState {
public:
  enum class Mode {
    Idle,
    LiveRecording,
    TurntableRecording,
    SweepRecording
  };

  bool isRecording() const { return mode_ != Mode::Idle; }
  Mode mode() const { return mode_; }

  bool startLiveRecording(const std::string& filepath, int width, int height, int fps = 30);
  bool startTurntable(const std::string& filepath, int width, int height, int totalFrames = 120, int fps = 30);
  bool startSweep(const std::string& filepath, int width, int height, int totalFrames = 120, int fps = 30);

  bool captureFrame(float screenX, float screenY, float width, float height,
                    int windowHeight, float scaleX, float scaleY);
  void stop();

  int currentFrame() const { return writer_.frameCount(); }
  int targetFrames() const { return targetFrames_; }
  float durationSeconds() const { return writer_.durationSeconds(); }
  const std::string& currentFilepath() const { return currentPath_; }
  const std::string& lastSavedPath() const { return lastSavedPath_; }
  const std::string& statusMessage() const { return statusMessage_; }
  bool hasStatusMessage() const { return !statusMessage_.empty(); }
  void setStatusMessage(const std::string& msg);
  void updateStatusFade();

private:
  VideoWriter writer_;
  Mode mode_ = Mode::Idle;
  int targetFrames_ = 0;
  int fps_ = 30;
  std::string currentPath_;
  std::string lastSavedPath_;
  std::string statusMessage_;
  std::chrono::steady_clock::time_point statusTime_;
};

} // namespace openmat::ide
