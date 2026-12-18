#pragma once

#include "yacsl/compiler/export.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/fs/common.hpp"
#include "yacsl/fs/file.hpp"
#include "yacsl/image/color_space.hpp"
#include "yacsl/math/vector.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::image {

struct Decoded {
  containers::Vector<u8> data;
  math::Vec2<usize>      size = {};
};
enum class DecodeError : u8 {
  FileOpenFailed,
  UnsupportedFormat,
  UnsupportedContents,
  InvalidContents,
};

containers::Result<Decoded, DecodeError>
decode_qoi(ranges::Slice<u8 const> encoded, Format format = Format::RGB_U8,
           ColorSpace color_space = ColorSpace::sRGB) noexcept YACSL_API;

containers::Result<Decoded, DecodeError>
decode_pbm(ranges::Slice<u8 const> encoded,
           Format                  format = Format::RGB_U8) noexcept YACSL_API;

inline containers::Result<Decoded, DecodeError>
decode(char const* path, Format format = Format::RGB_U8) noexcept {
  ranges::StringView pathsv = path;
  if (pathsv.ends_with(".qoi")) {
    auto opened = fs::File::open(path, fs::OpenFlags::Read);
    return decode_qoi(opened.value().read().slice(), format);
  }
  return DecodeError::UnsupportedFormat;
}

} // namespace yacsl::image
