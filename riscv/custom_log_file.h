// Custom logger interface for riscv-isa-sim
#ifndef _RISCV_CUSTOM_LOGFILE_H
#define _RISCV_CUSTOM_LOGFILE_H

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <functional>

// Abstract logger interface
// This allows customization of logging output without modifying fprintf calls
class log_writer_t {
public:
  virtual ~log_writer_t() = default;
  
  // Write formatted output (like fprintf)
  virtual int write(const char* format, va_list args) = 0;
  
  // Flush any buffered output
  virtual void flush() = 0;
};

// FILE-based logger (compatible with original log_file_t)
class file_log_writer_t : public log_writer_t {
public:
  file_log_writer_t(FILE* file) : file_(file) {}
  
  virtual int write(const char* format, va_list args) override {
    return vfprintf(file_, format, args);
  }
  
  virtual void flush() override {
    fflush(file_);
  }
  
private:
  FILE* file_;
};

// ostream-based logger (for custom loggers like spdlog)
class ostream_log_writer_t : public log_writer_t {
public:
  ostream_log_writer_t(std::ostream& stream) : stream_(stream) {}
  
  virtual int write(const char* format, va_list args) override {
    char buffer[4096];
    int result = vsnprintf(buffer, sizeof(buffer), format, args);
    if (result > 0) {
      stream_ << buffer;
    }
    return result;
  }
  
  virtual void flush() override {
    stream_.flush();
  }
  
private:
  std::ostream& stream_;
};

// Custom callback-based logger (for maximum flexibility)
class callback_log_writer_t : public log_writer_t {
public:
  using callback_t = std::function<void(const std::string&)>;
  
  callback_log_writer_t(callback_t callback) : callback_(callback) {}
  
  virtual int write(const char* format, va_list args) override {
    char buffer[4096];
    int result = vsnprintf(buffer, sizeof(buffer), format, args);
    if (result > 0 && callback_) {
      callback_(std::string(buffer));
    }
    return result;
  }
  
  virtual void flush() override {
    // Callback doesn't need flush
  }
  
private:
  callback_t callback_;
};

// Enhanced log_file_t that supports custom log writers
class custom_log_file_t {
public:
  // Constructor for file-based logging (compatible with original)
  custom_log_file_t(const char* path)
    : wrapped_file_(nullptr, &fclose),
      writer_(nullptr)
  {
    if (path) {
      wrapped_file_.reset(fopen(path, "w"));
      if (!wrapped_file_) {
        std::ostringstream oss;
        oss << "Failed to open log file at `" << path << "': "
            << strerror(errno);
        throw std::runtime_error(oss.str());
      }
      writer_ = std::make_unique<file_log_writer_t>(wrapped_file_.get());
    } else {
      // Default to stderr
      writer_ = std::make_unique<file_log_writer_t>(stderr);
    }
  }
  
  // Constructor for ostream-based logging
  explicit custom_log_file_t(std::ostream& stream)
    : wrapped_file_(nullptr, &fclose),
      writer_(std::make_unique<ostream_log_writer_t>(stream))
  {
  }
  
  // Constructor for custom log writer
  explicit custom_log_file_t(std::unique_ptr<log_writer_t> writer)
    : wrapped_file_(nullptr, &fclose),
      writer_(std::move(writer))
  {
  }
  
  // Get FILE* for backward compatibility
  FILE* get() { 
    return wrapped_file_ ? wrapped_file_.get() : stderr; 
  }
  
  // Printf-style logging through custom writer
  int printf(const char* format, ...) {
    if (!writer_) return 0;
    
    va_list args;
    va_start(args, format);
    int result = writer_->write(format, args);
    va_end(args);
    return result;
  }
  
  // Flush any buffered output
  void flush() {
    if (writer_) {
      writer_->flush();
    }
  }
  
  // Get the underlying writer for advanced usage
  log_writer_t* get_writer() { return writer_.get(); }
  
  // Support for existing fprintf-style code
  // This allows transparent replacement: fprintf(file, ...) -> fprintf(logger, ...)
  friend int fprintf(custom_log_file_t* logger, const char* format, ...) {
    if (!logger || !logger->writer_) return 0;
    
    va_list args;
    va_start(args, format);
    int result = logger->writer_->write(format, args);
    va_end(args);
    return result;
  }
  
  // Support for vfprintf variant
  friend int vfprintf(custom_log_file_t* logger, const char* format, va_list args) {
    if (!logger || !logger->writer_) return 0;
    return logger->writer_->write(format, args);
  }
  
  // Support for fflush
  friend int fflush(custom_log_file_t* logger) {
    if (logger && logger->writer_) {
      logger->writer_->flush();
    }
    return 0;
  }
  
private:
  std::unique_ptr<FILE, int(*)(FILE*)> wrapped_file_;
  std::unique_ptr<log_writer_t> writer_;
};

#endif
