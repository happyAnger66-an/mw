#include "mw_proto_util/proto_io.h"

#include <google/protobuf/text_format.h>
#include <google/protobuf/util/json_util.h>

#include <boost/filesystem.hpp>
#include <fstream>
#include <streambuf>
#include <string>

namespace mw_proto_util {

using google::protobuf::Message;

bool ReadTextProtoFile(const std::string& filename, Message* message) {
  boost::system::error_code error;
  if (!boost::filesystem::is_regular_file(filename, error)) {
    LOG(ERROR) << filename
               << " is not regular file, error code: " << error.value();
    return false;
  }
  std::ifstream input(filename);
  if (!input.is_open()) {
    return false;
  }
  google::protobuf::io::IstreamInputStream file_input(&input);
  return google::protobuf::TextFormat::Parse(&file_input, message);
}

bool WriteTextProtoFileApp(const std::string& filename,
                           const Message& message) {
  std::ofstream fw;
  fw.open(filename, std::ios::app);

  if (!fw.is_open()) {
    return false;
  }
  google::protobuf::io::OstreamOutputStream output(&fw);
  return google::protobuf::TextFormat::Print(message, &output);
}

bool WriteTextProtoFile(const std::string& filename, const Message& message) {
  std::ofstream output(filename);
  if (!output.is_open()) {
    return false;
  }
  google::protobuf::io::OstreamOutputStream file_output(&output);
  return google::protobuf::TextFormat::Print(message, &file_output);
}

bool MergeTextProtoFile(const std::string& filename, Message* message) {
  boost::system::error_code error;
  if (!boost::filesystem::is_regular_file(filename, error)) {
    LOG(ERROR) << filename
               << " is not regular file, error code: " << error.value();
    return false;
  }
  std::ifstream input(filename);
  if (!input.is_open()) {
    return false;
  }
  google::protobuf::io::IstreamInputStream file_input(&input);
  return google::protobuf::TextFormat::Merge(&file_input, message);
}

bool ReadBinaryProtoFile(const std::string& filename, Message* message) {
  boost::system::error_code error;
  if (!boost::filesystem::is_regular_file(filename, error)) {
    LOG(ERROR) << filename
               << " is not regular file, error code: " << error.value();
    return false;
  }
  std::ifstream istream(filename, std::ios::in | std::ios::binary);
  google::protobuf::io::IstreamInputStream input_stream(&istream);
  google::protobuf::io::CodedInputStream coded_stream(&input_stream);
  coded_stream.SetTotalBytesLimit(INT_MAX);
  return message->ParseFromCodedStream(&coded_stream);
}

bool WriteBinaryProtoFile(const std::string& filename, const Message& message) {
  std::ofstream output(filename,
                       std::ios::out | std::ios::trunc | std::ios::binary);
  if (!output.is_open()) {
    return false;
  }
  return message.SerializeToOstream(&output);
}

bool ReadJsonProtoFile(const std::string& filename, Message* message,
                       bool ignore_unknown_fields, ParseStatus* parse_status) {
  boost::system::error_code error;
  if (!boost::filesystem::is_regular_file(filename, error)) {
    LOG(ERROR) << filename
               << " is not regular file, error code: " << error.value();
    return false;
  }
  std::ifstream input(filename);
  if (!input.is_open()) {
    LOG(ERROR) << "Failed to open file: " << filename;
    return false;
  }
  std::string str;
  input.seekg(0, std::ios::end);
  str.reserve(input.tellg());
  input.seekg(0, std::ios::beg);
  str.assign((std::istreambuf_iterator<char>(input)),
             std::istreambuf_iterator<char>());

  if (!ReadJsonProtoString(str, message, ignore_unknown_fields, parse_status)) {
    LOG(ERROR) << "Failed conversion json proto filename: " << filename;
    return false;
  }

  return true;
}

bool WriteJsonProtoFileAPP(const std::string& filename,
                           const Message& message) {
  std::ofstream fw;
  fw.open(filename, std::ios::app);
  if (!fw.is_open()) {
    LOG(ERROR) << "Failed to open file: " << filename;
    return false;
  }
  std::string result;
  if (!WriteJsonProtoString(message, &result)) {
    return false;
  }
  fw << '[' << "\n";
  fw << result;
  fw << ']' << "\n";
  return true;
}

bool WriteJsonProtoFile(const std::string& filename, const Message& message) {
  std::ofstream output(filename);
  if (!output.is_open()) {
    LOG(ERROR) << "Failed to open file: " << filename;
    return false;
  }
  std::string result;
  if (!WriteJsonProtoString(message, &result)) {
    return false;
  }
  output << result;
  return true;
}

bool ReadJsonProtoString(const std::string& json_text,
                         google::protobuf::Message* message,
                         bool ignore_unknown_fields,
                         ParseStatus* parse_status) {
  google::protobuf::util::JsonParseOptions options;
  options.ignore_unknown_fields = false;
  if (parse_status) {
    *parse_status = ParseStatus();
  }

  // First attempt to parse without ignoring unknown fields, regardless of the
  // value of |ignore_unknown_fields| input. If it fails and
  // |ignore_unknown_fields| is true, we will try a second time and emit proper
  // warning message.
  const google::protobuf::util::Status status =
      google::protobuf::util::JsonStringToMessage(json_text, message, options);
  if (status.ok()) {
    return true;
  }

  if (ignore_unknown_fields) {
    options.ignore_unknown_fields = true;
    const bool is_ok =
        google::protobuf::util::JsonStringToMessage(json_text, message, options)
            .ok();
    if (is_ok) {
      LOG(WARNING) << "Unknown fields of " << message->GetDescriptor()->name()
                   << " proto are ignored.";
      LOG(WARNING) << status.ToString();
      if (parse_status) {
        parse_status->unknown_fields_ignored = true;
        parse_status->unknown_fields_message = status.ToString();
      }
      return true;
    }
  }

  LOG(ERROR) << "Failed to convert json string to proto message: content:\n"
             << json_text;
  return false;
}

bool WriteJsonProtoString(const google::protobuf::Message& message,
                          std::string* json_text) {
  google::protobuf::util::JsonPrintOptions options;
  options.always_print_primitive_fields = true;
  options.add_whitespace = true;
  const bool is_ok =
      google::protobuf::util::MessageToJsonString(message, json_text, options)
          .ok();
  if (!is_ok) {
    LOG(ERROR) << "Failed to convert proto message to json format.";
    return false;
  }
  return true;
}

ProtoStreamReader::ProtoStreamReader(const std::string& filename) {
  boost::system::error_code error;
  CHECK(boost::filesystem::is_regular_file(filename, error))
      << filename << " is not regular file, error code: " << error.value();
  fd_ = open(filename.c_str(), O_RDONLY);
  CHECK_NE(fd_, -1) << " Fail to open file " << filename;
  raw_input_ = new google::protobuf::io::FileInputStream(fd_);
  coded_input_ = new google::protobuf::io::CodedInputStream(raw_input_);
  coded_input_->SetTotalBytesLimit(INT_MAX);
}

ProtoStreamReader::~ProtoStreamReader() {
  delete coded_input_;
  delete raw_input_;
  close(fd_);
}

bool ProtoStreamReader::ReadMessage(Message* message) {
  uint32_t size;
  // TODO(tingbo): find out why there is size 0.
  if (!coded_input_->ReadVarint32(&size)) {
    return false;
  }
  // Tell the stream not to read beyond that size.
  auto limit = coded_input_->PushLimit(size);

  // Parse the message.
  if (!message->ParseFromCodedStream(coded_input_)) {
    return false;
  }

  if (!coded_input_->ConsumedEntireMessage()) {
    return false;
  }
  // Release the limit.
  coded_input_->PopLimit(limit);
  return true;
}

ProtoStreamWriter::ProtoStreamWriter(const std::string& filename) {
  fd_ = open(filename.c_str(), O_CREAT | O_WRONLY | O_TRUNC,
             S_IRWXU | S_IRWXG | S_IROTH);
  CHECK_NE(fd_, -1) << " Fail to open file " << filename;
  raw_output_ = new google::protobuf::io::FileOutputStream(fd_);
  coded_output_ = new google::protobuf::io::CodedOutputStream(raw_output_);
}

ProtoStreamWriter::~ProtoStreamWriter() {
  delete coded_output_;
  delete raw_output_;
  close(fd_);
}

bool ProtoStreamWriter::WriteMessage(const Message& message) {
  const int size = message.ByteSizeLong();
  coded_output_->WriteVarint32(size);
  return message.SerializeToCodedStream(coded_output_);
}

TextProtoStreamReader::TextProtoStreamReader(const std::string& filename) {
  boost::system::error_code error;
  CHECK(boost::filesystem::is_regular_file(filename, error))
      << filename << " is not regular file, error code: " << error.value();
  text_stream_.open(filename, std::ifstream::in);
  CHECK(text_stream_.is_open()) << " Fail to open file " << filename;
}

TextProtoStreamReader::~TextProtoStreamReader() { text_stream_.close(); }

bool TextProtoStreamReader::ReadMessage(Message* message) {
  // Get the length of the proto.
  int size = -1;
  text_stream_ >> size;
  if (size < 0) {
    return false;
  }
  // Read proto content.
  std::string content(size, '\0');
  text_stream_.read(&content[0], size);

  // Parse to proto.
  return google::protobuf::TextFormat::ParseFromString(content, message);
}

TextProtoStreamWriter::TextProtoStreamWriter(const std::string& filename) {
  text_stream_.open(filename);
  CHECK(text_stream_.is_open()) << " Fail to open file " << filename;
}

TextProtoStreamWriter::~TextProtoStreamWriter() { text_stream_.close(); }

bool TextProtoStreamWriter::WriteMessage(const Message& message) {
  const std::string text_proto = message.DebugString();
  const int size = text_proto.size();
  text_stream_ << size << text_proto;
  return true;
}

}  // namespace mw_proto_util
