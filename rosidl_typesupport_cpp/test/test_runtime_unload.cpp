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

#include <dlfcn.h>

TEST(TestRuntimeUnload, releases_last_library_handle)
{
  for (int i = 0; i < 2; ++i) {
    void * library = dlopen(ROSIDL_TYPESUPPORT_CPP_LIBRARY_PATH, RTLD_NOW | RTLD_LOCAL);
    ASSERT_NE(library, nullptr) << dlerror();
    EXPECT_EQ(dlclose(library), 0);

    void * remaining = dlopen(ROSIDL_TYPESUPPORT_CPP_LIBRARY_PATH, RTLD_NOW | RTLD_NOLOAD);
    EXPECT_EQ(remaining, nullptr);
    if (remaining) {
      EXPECT_EQ(dlclose(remaining), 0);
    }
  }
}
