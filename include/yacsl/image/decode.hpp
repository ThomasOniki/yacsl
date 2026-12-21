#pragma once

#include "yacsl/compiler/export.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/fs/common.hpp"
#include "yacsl/fs/file.hpp"
#include "yacsl/fs/path.hpp"
#include "yacsl/image/color_space.hpp"
#include "yacsl/math/vector.hpp"
#include "yacsl/ranges/slice.hpp"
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

inline containers::Result<Decoded, DecodeError>
decode(fs::Path const& path, Format format = Format::RGB_U8,
       ColorSpace color_space = ColorSpace::sRGB) noexcept {
  if (path.extension() == "qoi") {
    auto opened = fs::File::open(path, fs::OpenFlags::Read);
    if (opened.is_error()) {
      return DecodeError::FileOpenFailed;
    }
    return decode_qoi(opened.value_unchecked().read().slice(), format,
                      color_space);
  }
  return DecodeError::UnsupportedFormat;
}

} // namespace yacsl::image
