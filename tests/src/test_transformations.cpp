#include <stdio.h>

#include "yacsl/math/matrix.hpp"
#include "yacsl/math/transformations.hpp"
#include "yacsl/math/vector.hpp"
#include "yacsl/type_aliases.hpp"

using yacsl::f32, yacsl::math::Vec3, yacsl::math::Vec4, yacsl::math::Mat4;

static_assert(yacsl::math::translate(Vec3<f32>{10, 20, 30}) *
                  Vec4<f32>{1, 2, 3, 1} ==
              Vec4<f32>{11, 22, 33, 1});

int main() { puts("The tests are all compile time."); }
