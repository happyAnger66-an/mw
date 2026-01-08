// I/O utilities for protobuf.
#pragma once

#include "mw_base/macros.h"
#include <fcntl.h>
#include <glog/logging.h>
#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/io/zero_copy_stream_impl.h>
#include <google/protobuf/message.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <fstream>
#include <string>
#include <vector>

namespace mw_proto_util {

// Reads a proto from a file in text format. Returns false if fails to read.
bool ReadTextProtoFile(const std::string& filename,
                       google::protobuf::Message* message);
//
bool WriteTextProtoFileApp(const std::string& filename,
                           const google::protobuf::Message& message);

// Add to write a proto to a file in text format. Returns false if fails to
// write.
bool WriteTextProtoFile(const std::string& filename,
                        const google::protobuf::Message& message);

// Merges with proto from a file in text format with input proto.
// Field with value equal to default value has to be explicitly written in file;
// otherwise the field would not be merged. Repeated fields are appended.
// Returns false if fails to read file.
bool MergeTextProtoFile(const std::string& filename,
                        google::protobuf::Message* message);

// Reads a proto from a file in binary format. Returns false if fails to read.
bool ReadBinaryProtoFile(const std::string& filename,
                         google::protobuf::Message* message);

// Writes a proto to a file in text format. Returns false if fails to write.
bool WriteBinaryProtoFile(const std::string& filename,
                          const google::protobuf::Message& message);

struct ParseStatus {
  bool unknown_fields_ignored = false;
  // If there are unknown fields ignored, this field will be set with a warning
  // message.
  std::string unknown_fields_message;
};

// Reads a proto from a file in json format. Returns false if fails to read.
bool ReadJsonProtoFile(const std::string& filename,
                       google::protobuf::Message* message,
                       bool ignore_unknown_fields = false,
                       ParseStatus* parse_status = nullptr);

// Add to write a proto to a file in json format. Returns false if fails to
// write.
bool WriteJsonProtoFileAPP(const std::string& filename,
                           const google::protobuf::Message& message);

// Writes a proto to a file in json format. Returns false if fails to write.
bool WriteJsonProtoFile(const std::string& filename,
                        const google::protobuf::Message& message);

bool ReadJsonProtoString(const std::string& json_text,
                         google::protobuf::Message* message,
                         bool ignore_unknown_fields = false,
                         ParseStatus* parse_status = nullptr);

bool WriteJsonProtoString(const google::protobuf::Message& message,
                          std::string* json_text);

// Returns a proto's serialized binary string. Dies if fails to serialize.
inline std::string SerializeToStringOrDie(
    const google::protobuf::Message& proto) {
  std::string binary_str;
  CHECK(proto.SerializeToString(&binary_str));
  return binary_str;
}

// Stream reader for protos.
// Note: Simply let it out of scope to Deconstruct the object right after use.
class ProtoStreamReader {
 public:
  explicit ProtoStreamReader(const std::string& filename);
  DISALLOW_COPY_AND_ASSIGN(ProtoStreamReader);
  virtual ~ProtoStreamReader();

  // Reads a message from the stream, and returns false if it fails.
  bool ReadMessage(google::protobuf::Message* message);

 private:
  int fd_;
  google::protobuf::io::ZeroCopyInputStream* raw_input_;
  google::protobuf::io::CodedInputStream* coded_input_;
};

// Stream writer for protos.
// Note: Simply let it out of scope to Deconstruct the object right after use.
class ProtoStreamWriter {
 public:
  explicit ProtoStreamWriter(const std::string& filename);
  DISALLOW_COPY_AND_ASSIGN(ProtoStreamWriter);
  virtual ~ProtoStreamWriter();

  // Writes a message to the stream, and returns false if it fails.
  bool WriteMessage(const google::protobuf::Message& message);

 private:
  int fd_;
  google::protobuf::io::ZeroCopyOutputStream* raw_output_;
  google::protobuf::io::CodedOutputStream* coded_output_;
};

// Stream reader for txt protos.
// Note: Simply let it out of scope to Deconstruct the object right after use.
class TextProtoStreamReader {
 public:
  explicit TextProtoStreamReader(const std::string& filename);
  DISALLOW_COPY_AND_ASSIGN(TextProtoStreamReader);
  virtual ~TextProtoStreamReader();

  // Reads a message from the stream, and returns false if it fails.
  bool ReadMessage(google::protobuf::Message* message);

 private:
  std::ifstream text_stream_;
};

// Stream writer for txt protos.
// Note: Simply let it out of scope to Deconstruct the object right after use.
class TextProtoStreamWriter {
 public:
  explicit TextProtoStreamWriter(const std::string& filename);
  DISALLOW_COPY_AND_ASSIGN(TextProtoStreamWriter);
  virtual ~TextProtoStreamWriter();

  // Writes a message to the stream, and returns false if it fails.
  bool WriteMessage(const google::protobuf::Message& message);

 private:
  std::ofstream text_stream_;
};

// Reads multiple messages from a file, and returns a vector of the messages.
template <class T>
std::vector<T> ReadMessagesFromFile(const std::string& filename) {
  ProtoStreamReader reader(filename);
  std::vector<T> messages;
  T message;
  while (reader.ReadMessage(&message)) {
    messages.emplace_back(message);
  }
  return messages;
}

// Writes a vector messages to a single file. Returns false if write fails.
template <class T>
bool WriteMessagesToFile(const std::string& filename,
                         const std::vector<T>& messages) {
  ProtoStreamWriter writer(filename);
  for (const auto& message : messages) {
    if (!writer.WriteMessage(message)) {
      return false;
    }
  }
  return true;
}

}  // namespace mw_proto_util
