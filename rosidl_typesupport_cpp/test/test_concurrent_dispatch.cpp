// Copyright 2026 NVIDIA CORPORATION & AFFILIATES
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <gtest/gtest.h>

#include <future>
#include <vector>

#include "rcpputils/shared_library.hpp"
#include "rosidl_typesupport_c/type_support_map.h"
#include "rosidl_typesupport_cpp/identifier.hpp"
#include "rosidl_typesupport_cpp/message_type_support_dispatch.hpp"
#include "rosidl_typesupport_cpp/service_type_support_dispatch.hpp"

namespace
{
template<typename Handle, typename Dispatch>
void concurrent_dispatch(const char * symbol, Dispatch dispatch)
{
  const char * identifiers[] = {"test_type_support1"};
  const char * symbols[] = {symbol};
  void * libraries[] = {nullptr};
  const type_support_map_t map{1, "rosidl_typesupport_cpp", identifiers, symbols, libraries};
  Handle handle{};
  handle.typesupport_identifier = rosidl_typesupport_cpp::typesupport_identifier;
  handle.data = &map;
  std::promise<void> start;
  auto ready = start.get_future().share();
  std::vector<std::future<const Handle *>> workers;
  for (int i = 0; i < 16; ++i) {
    workers.push_back(std::async(std::launch::async, [&, ready] {
        ready.wait();
        return dispatch(&handle, identifiers[0]);
      }));
  }
  start.set_value();
  const Handle * expected = nullptr;
  for (auto & worker : workers) {
    auto * result = worker.get();
    EXPECT_NE(result, nullptr);
    if (expected == nullptr) {
      expected = result;
    }
    EXPECT_EQ(result, expected);
  }
  // Concurrent initialization must leave only one library owner in the cache.
  // Releasing it lets leak checks detect any allocations lost to overwritten entries.
  delete static_cast<rcpputils::SharedLibrary *>(libraries[0]);
}
}  // namespace

TEST(TestConcurrentDispatch, message)
{
  concurrent_dispatch<rosidl_message_type_support_t>("test_message_type_support",
    rosidl_typesupport_cpp::get_message_typesupport_handle_function);
}

TEST(TestConcurrentDispatch, service)
{
  concurrent_dispatch<rosidl_service_type_support_t>("test_service_type_support",
    rosidl_typesupport_cpp::get_service_typesupport_handle_function);
}
