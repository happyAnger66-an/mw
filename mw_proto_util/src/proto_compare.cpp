#include "mw_proto_util/proto_compare.h"

#include <string>

#include "google/protobuf/util/field_comparator.h"
#include "google/protobuf/util/message_differencer.h"

using google::protobuf::Message;
using google::protobuf::util::DefaultFieldComparator;
using google::protobuf::util::MessageDifferencer;

namespace mw_proto_util {

bool Equals(const Message& a, const Message& b, std::string* diff) {
  MessageDifferencer differencer;
  DefaultFieldComparator comparator;
  comparator.set_float_comparison(DefaultFieldComparator::APPROXIMATE);
  differencer.set_field_comparator(&comparator);
  differencer.set_repeated_field_comparison(MessageDifferencer::AS_LIST);
  differencer.set_scope(MessageDifferencer::FULL);
  if (diff != nullptr) {
    differencer.ReportDifferencesToString(diff);
  }
  return differencer.Compare(a, b);
}

bool UnorderedEquals(const Message& a, const Message& b) {
  MessageDifferencer differencer;
  DefaultFieldComparator comparator;
  comparator.set_float_comparison(DefaultFieldComparator::APPROXIMATE);
  differencer.set_field_comparator(&comparator);
  differencer.set_repeated_field_comparison(MessageDifferencer::AS_SET);
  differencer.set_scope(MessageDifferencer::FULL);
  return differencer.Compare(a, b);
}

bool NanEquals(const Message& a, const Message& b) {
  MessageDifferencer differencer;
  DefaultFieldComparator comparator;
  comparator.set_float_comparison(DefaultFieldComparator::APPROXIMATE);
  comparator.set_treat_nan_as_equal(true);
  differencer.set_field_comparator(&comparator);
  differencer.set_repeated_field_comparison(MessageDifferencer::AS_LIST);
  differencer.set_scope(MessageDifferencer::FULL);
  return differencer.Compare(a, b);
}

bool PartiallyEquals(const Message& a, const Message& b) {
  MessageDifferencer differencer;
  DefaultFieldComparator comparator;
  comparator.set_float_comparison(DefaultFieldComparator::APPROXIMATE);
  differencer.set_field_comparator(&comparator);
  differencer.set_repeated_field_comparison(MessageDifferencer::AS_LIST);
  differencer.set_scope(MessageDifferencer::PARTIAL);
  return differencer.Compare(a, b);
}

bool PartiallyUnorderedEquals(const Message& a, const Message& b) {
  MessageDifferencer differencer;
  DefaultFieldComparator comparator;
  comparator.set_float_comparison(DefaultFieldComparator::APPROXIMATE);
  differencer.set_field_comparator(&comparator);
  differencer.set_repeated_field_comparison(MessageDifferencer::AS_SET);
  differencer.set_scope(MessageDifferencer::PARTIAL);
  return differencer.Compare(a, b);
}

}  // namespace mw_proto_util
