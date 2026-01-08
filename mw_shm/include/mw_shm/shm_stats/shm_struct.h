#pragma once

#include <memory>
#include <string>

#include <boost/interprocess/allocators/allocator.hpp>
#include <boost/interprocess/containers/deque.hpp>
#include <boost/interprocess/containers/map.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/interprocess/containers/vector.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/sync/interprocess_condition.hpp>
#include <boost/interprocess/sync/interprocess_mutex.hpp>
#include <boost/interprocess/sync/scoped_lock.hpp>

namespace shm_stats {

using namespace boost::interprocess;

typedef allocator<double, managed_shared_memory::segment_manager>
    ShmDoubleAllocator;
typedef deque<double, ShmDoubleAllocator> ShmDoubleQueue;

typedef allocator<char, managed_shared_memory::segment_manager>
    ShmCharAllocator;
typedef basic_string<char, std::char_traits<char>, ShmCharAllocator> SHMString;
typedef allocator<SHMString, managed_shared_memory::segment_manager>
    ShmStringAllocator;
typedef vector<SHMString, ShmStringAllocator> ShmStringVector;

typedef std::pair<const SHMString, SHMString> ss_map_value_type;
typedef map<SHMString, SHMString, std::less<SHMString>, ss_map_value_type>
    ShmStrStrMap;
}  // namespace shm_stats