#pragma once

#include <string>

#include "google/protobuf/message.h"

namespace mw_proto_util {

// Compares two messages, and returns the result. Floats and doubles are
// compared approximately.
bool Equals(const google::protobuf::Message& a,
            const google::protobuf::Message& b, std::string* diff = nullptr);

// The same as above, except it ignores orders of repeated fields.
bool UnorderedEquals(const google::protobuf::Message& a,
                     const google::protobuf::Message& b);

// Compares two messages which may contain NaN. This function shall treat
// floats or doubles that are both NaN as equal.
bool NanEquals(const google::protobuf::Message& a,
               const google::protobuf::Message& b);

// Compares two messages partially. Only fields present in the first message are
// considered; fields set only in the second message will be skipped during
// comparison.
bool PartiallyEquals(const google::protobuf::Message& a,
                     const google::protobuf::Message& b);

// The same as above, except it ignores orders of repeated fields.
bool PartiallyUnorderedEquals(const google::protobuf::Message& a,
                              const google::protobuf::Message& b);

}  // namespace mw_proto_util
