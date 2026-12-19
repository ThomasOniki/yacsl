#include "yacsl/debug/demangle.hpp"
#include "yacsl/containers/string.hpp"
// #include "yacsl/containers/vector.hpp"
// #include "yacsl/fmt/atoi.hpp"
// #include "yacsl/memory/lifetimes.hpp"
#include "yacsl/ranges/string_view.hpp"
// #include "yacsl/type_aliases.hpp"

namespace yacsl::debug {

// namespace {
// class Demangler {
// public:
//   containers::String const& demangle(this Demangler&    self,
//                                      ranges::StringView mangled_func)
//                                      noexcept {
//     self._mangled       = mangled_func.begin();
//     self._has_templates = false;
//     self._demangled.clear();
//
//     if (!self.skip("_Z")) {
//       self._demangled += self._mangled;
//       return self._demangled;
//     }
//     self.demangle_string();
//
//     // There is no substitute for the whole function name for some reason.
//     self._substitutes.pop();
//
//     containers::String return_type;
//
//     bool has_templates = self._has_templates;
//
//     if (has_templates) {
//       containers::String func = memory::move(self._demangled);
//       self.demangle_type();
//       return_type     = memory::move(self._demangled);
//       self._demangled = func;
//     }
//
//     self._demangled += '(';
//     if (*self._mangled == 'v' && self._mangled + 1 == mangled_func.end()) {
//       ++self._mangled;
//     }
//     if (self._mangled != mangled_func.end()) {
//       for (;;) {
//         self.demangle_type();
//         if (self._mangled == mangled_func.end()) {
//           break;
//         }
//         self._demangled += ", ";
//       }
//     }
//     self._demangled += ')';
//
//     if (has_templates) {
//       containers::String func = memory::move(self._demangled);
//       self._demangled               = memory::move(return_type);
//       self._demangled += ' ';
//       self._demangled += func;
//     }
//
//     return self._demangled;
//   }
//
// private:
//   void demangle_string(this Demangler& self) noexcept {
//     self._substitute_beginings.push(self._demangled.len());
//     bool is_nested = self.skip('N');
//
//     for (bool is_first = true;; is_first = false) {
//       Modules const modules        = self.demangle_modules();
//       bool const    is_substituted = self.is_substitution();
//
//       if (!is_first) {
//         self._demangled += "::";
//       }
//
//       if (is_substituted) {
//         self._demangled += self.substitution();
//       } else {
//         self.skip('L');
//
//         char const* end = fmt::num_end(self._mangled);
//         auto const  len = fmt::atoi<usize>(self._mangled, end);
//
//         ranges::StringView const     chunk(end, len);
//         constexpr ranges::StringView anonymous_ns = "_GLOBAL__N_";
//         if (chunk.len() >= anonymous_ns.len() &&
//             ranges::StringView(chunk.data(), anonymous_ns.len()) ==
//                 anonymous_ns) {
//           self._demangled += "(anonymous namespace)";
//         } else {
//           self._demangled += chunk;
//         }
//         self._mangled = chunk.end();
//       }
//
//       for (Modules::Submodule const submodule : modules.submodules) {
//         if (submodule.is_substitution) {
//           continue;
//         }
//         self._substitutes.push(self._demangled.len() + 1,
//                                        submodule.end +
//                                        self._demangled.len());
//       }
//       if (!is_substituted) {
//         self._substitutes.push(
//             self._substitute_beginings[self._substitute_beginings.len() -
//             1], self._demangled.len());
//       }
//       self._demangled += modules.module_string;
//
//       if (*self._mangled == 'I') {
//         self.demangle_template_args();
//         self._substitutes.push(
//             self._substitute_beginings[self._substitute_beginings.len() -
//             1], self._demangled.len());
//       }
//
//       if (!is_nested || self.skip('E')) {
//         break;
//       }
//     }
//     self._substitute_beginings.pop();
//   }
//
//   void demangle_type(this Demangler& self) noexcept {
//     ranges::StringView qualifiers = self.get_mangled_qualifiers();
//
//     if (self._mangled[0] == 'D' && self._mangled[1] == 'p') {
//       self.demangle_template_parameter_pack(qualifiers);
//       return;
//     }
//
//     if (*self._mangled == 'A') {
//       self.demangle_array_type(qualifiers);
//       return;
//     }
//     if (self.skip('T')) {
//       usize       index = 0;
//       char const* end   = self._mangled;
//       if (*self._mangled != '_') {
//         end   = fmt::num_end(self._mangled);
//         index = fmt::atoi<usize>(self._mangled, end) + 1;
//       }
//       if (index < self._template_args.len()) {
//         self._demangled.append(
//             &self._demangled[self._template_args[index].begin],
//             self._template_args[index].end -
//             self._template_args[index].begin);
//       }
//       self._mangled = end + 1;
//     } else if ((*self._mangled >= '0' && *self._mangled <= '9') ||
//                *self._mangled == 'N' || *self._mangled == 'W' ||
//                self.is_substitution()) {
//       self.demangle_string();
//     } else {
//       self.demangle_builtin_type_id();
//     }
//     self.demangle_type_qualifiers(qualifiers);
//   }
//
//   void
//   demangle_template_parameter_pack(this Demangler&    self,
//                                    ranges::StringView qualifiers) noexcept {
//     using yacsl::ranges::operator""_sv;
//     self._mangled += "Dp"_sv.len();
//     if (*self._mangled == 'T') {
//       self.demangle_type();
//       self.demangle_type_qualifiers(qualifiers);
//     } else {
//       self.demangle_type();
//       self.demangle_type_qualifiers(qualifiers);
//       self._demangled += "...";
//     }
//   }
//
//   void demangle_array_type(this Demangler&    self,
//                            ranges::StringView qualifiers) noexcept {
//     ++self._mangled;
//     char const*              end = fmt::num_end(self._mangled);
//     ranges::StringView const arr_len(self._mangled, end);
//     self._mangled = end + 1;
//     self.demangle_type();
//     ranges::StringView prefix = " [";
//     if (qualifiers.len() > 0) {
//       self._demangled += " (";
//       self.demangle_type_qualifiers(qualifiers);
//       prefix = ") [";
//     }
//     char* data = self._demangled.grow(prefix.len() + arr_len.len() + 1);
//     memory::copy(prefix.slice(), data);
//     memory::copy(arr_len.slice(), data + prefix.len());
//     data[prefix.len() + arr_len.len()] = ']';
//   }
//
//   void demangle_type_qualifiers(this Demangler&    self,
//                                 ranges::StringView mangled) noexcept {
//     for (char const* it = mangled.end() - 1; it != mangled.begin() - 1; --it)
//     {
//       switch (*it) {
//       case 'K':
//         self._demangled += " const";
//         break;
//       case 'V':
//         self._demangled += " volatile";
//         break;
//       case 'P':
//         self._demangled += '*';
//         break;
//       case 'R':
//         self._demangled += '&';
//         break;
//       case 'O':
//         self._demangled += "&&";
//         break;
//       default:
//         break;
//       }
//     }
//   }
//
//   ranges::StringView get_mangled_qualifiers(this Demangler& self) noexcept {
//     char const* begin = self._mangled;
//     while (*self._mangled == 'K' || *self._mangled == 'V' ||
//            *self._mangled == 'P' || *self._mangled == 'R' ||
//            *self._mangled == 'O') {
//       ++self._mangled;
//     }
//     return {begin, self._mangled};
//   }
//
//   void demangle_template_args(this Demangler& self) noexcept {
//     self._has_templates = true;
//     ++self._mangled;
//     self._demangled += '<';
//
//     if (self.skip('E')) {
//       self._demangled += '>';
//       return;
//     }
//
//     ++self._template_nesting_level;
//     for (;;) {
//       usize arg_begin = self._demangled.len();
//       if (self.skip('J')) {
//         if (!self.skip('E')) {
//           for (;;) {
//             self.demangle_template_arg();
//             if (self.skip('E')) {
//               break;
//             }
//             self._demangled += ", ";
//           }
//         }
//       } else {
//         self.demangle_template_arg();
//       }
//       if (self._template_nesting_level == 1) {
//         self._template_args.push(arg_begin, self._demangled.len());
//       }
//       if (self.skip('E')) {
//         break;
//       }
//       if (arg_begin != self._demangled.len()) {
//         self._demangled += ", ";
//       }
//     }
//     --self._template_nesting_level;
//     self._demangled += '>';
//   }
//
//   void demangle_template_arg(this Demangler& self) noexcept {
//     if (*self._mangled == 'L') {
//       self.demangle_litteral();
//     } else if (self.skip('X')) {
//       while (*self._mangled != 'E') {
//         self.demangle_expression();
//       }
//       ++self._mangled;
//     } else {
//       self.demangle_type();
//     }
//   }
//
//   void demangle_litteral(this Demangler& self) noexcept {
//     ++self._mangled;
//     switch (*self._mangled) {
//     case 'i':
//       ++self._mangled;
//       self._demangle_untilE();
//       break;
//     case 'j':
//       ++self._mangled;
//       self._demangle_untilE();
//       self._demangled += 'u';
//       break;
//     case 'l':
//       ++self._mangled;
//       self._demangle_untilE();
//       self._demangled += 'l';
//       break;
//     case 'm':
//       ++self._mangled;
//       self._demangle_untilE();
//       self._demangled += "ul";
//       break;
//     case 'x':
//       ++self._mangled;
//       self._demangle_untilE();
//       self._demangled += "ll";
//       break;
//     case 'y':
//       ++self._mangled;
//       self._demangle_untilE();
//       self._demangled += "ull";
//       break;
//     default:
//       self._demangled += '(';
//       self.demangle_type();
//       self._demangled += ')';
//       self._demangle_untilE();
//       break;
//     }
//   }
//
//   void _demangle_untilE(this Demangler& self) noexcept {
//     char const* begin = self._mangled;
//     while (*self._mangled != 'E') {
//       ++self._mangled;
//     }
//     self._demangled += ranges::StringView{begin, self._mangled};
//     ++self._mangled;
//   }
//
//   void demangle_expression(this Demangler& self) noexcept {
//     if (self.skip("tl")) {
//       self.demangle_type_litteral();
//     } else if (self.skip("sP")) {
//       self._demangled += "sizeof ...(";
//       while (*self._mangled != 'E') {
//         self.demangle_template_arg();
//       }
//       ++self._mangled;
//       self._demangled += ')';
//     }
//   }
//
//   void demangle_type_litteral(this Demangler& self) noexcept {
//     self.demangle_type();
//     self._demangled += '{';
//     for (;;) {
//       if (*self._mangled == 'L') {
//         self.demangle_litteral();
//       }
//       self.demangle_expression();
//       if (self.skip('E')) {
//         break;
//       }
//       self._demangled += ", ";
//     }
//     self._demangled += '}';
//   }
//
//   [[nodiscard]] bool is_substitution(this Demangler const& self) noexcept {
//     return self._mangled[0] == 'S' &&
//            (self._mangled[1] == '_' ||
//             (self._mangled[1] >= '0' && self._mangled[1] <= '9') ||
//             (self._mangled[1] >= 'A' && self._mangled[1] <= 'Z'));
//   }
//
//   [[nodiscard]] ranges::StringView substitution(this Demangler& self)
//   noexcept {
//     self.skip('S');
//
//     usize index = 0;
//     if (!self.skip('_')) {
//       index = 1;
//       for (;;) {
//         if (*self._mangled <= '9') {
//           index += static_cast<usize>(*self._mangled) - '0';
//         } else {
//           index += static_cast<usize>(*self._mangled) - 'A' + 10;
//         }
//         ++self._mangled;
//         if (self.skip('_')) {
//           break;
//         }
//         index *= 36;
//       }
//     }
//     if (index >= self._substitutes.len()) {
//       return {self._demangled.data(), static_cast<usize>(0)};
//     }
//     return {&self._demangled[self._substitutes[index].begin],
//             self._substitutes[index].end - self._substitutes[index].begin};
//   }
//
//   struct Modules {
//     struct Submodule {
//       alignas(16) usize end;
//       bool is_substitution = false;
//     };
//     containers::String            module_string;
//     containers::Vector<Submodule> submodules;
//   };
//
//   Modules demangle_modules(this Demangler& self) noexcept {
//     Modules ret;
//     for (;;) {
//       ranges::StringView to_add;
//       bool const         is_substituted = !self.skip('W');
//       if (is_substituted) {
//         if (!self.is_substitution()) {
//           break;
//         }
//         char const*              before_sub = self._mangled;
//         ranges::StringView const sub        = self.substitution();
//         if (sub.data() == self._demangled.data() || sub.data()[-1] != '@') {
//           self._mangled = before_sub;
//           break;
//         }
//         to_add = sub;
//       } else {
//         char const* end = fmt::num_end(self._mangled);
//         auto const  len = fmt::atoi<usize>(self._mangled, end);
//         self._mangled   = end + len;
//         to_add          = ranges::StringView(end, self._mangled);
//       }
//
//       char* bytes = ret.module_string.grow(to_add.len() + 1);
//
//       if (ret.module_string.len() == to_add.len() + 1) {
//         bytes[0] = '@';
//       } else {
//         bytes[0] = '.';
//       }
//
//       memory::copy(to_add.slice(), bytes + 1);
//       ret.submodules.push(ret.module_string.len(), is_substituted);
//     }
//     return ret;
//   }
//
//   // NOLINTNEXTLINE(google-readability-function-size)
//   void demangle_builtin_type_id(this Demangler& self) noexcept {
//     using yacsl::ranges::operator""_sv;
//     switch (*self._mangled) {
//     case 'v':
//       self._demangled += "void";
//       break;
//     case 'w':
//       self._demangled += "wchar_t";
//       break;
//     case 'b':
//       self._demangled += "bool";
//       break;
//     case 'c':
//       self._demangled += "char";
//       break;
//     case 'a':
//       self._demangled += "signed char";
//       break;
//     case 'h':
//       self._demangled += "unsigned char";
//       break;
//     case 's':
//       self._demangled += "short";
//       break;
//     case 't':
//       self._demangled += "unsigned short";
//       break;
//     case 'i':
//       self._demangled += "int";
//       break;
//     case 'j':
//       self._demangled += "unsigned int";
//       break;
//     case 'l':
//       self._demangled += "long";
//       break;
//     case 'm':
//       self._demangled += "unsigned long";
//       break;
//     case 'x':
//       self._demangled += "long long";
//       break;
//     case 'y':
//       self._demangled += "unsigned long long";
//       break;
//     case 'n':
//       self._demangled += "__int128";
//       break;
//     case 'o':
//       self._demangled += "unsigned __int128";
//       break;
//     case 'f':
//       self._demangled += "float";
//       break;
//     case 'd':
//       self._demangled += "double";
//       break;
//     case 'e':
//       self._demangled += "long double";
//       break;
//     case 'g':
//       self._demangled += "__float128 (ABI extension)";
//       break;
//     case 'z':
//       self._demangled += "...";
//       break;
//     case 'D':
//       switch (self._mangled[1]) {
//       case 'u':
//         self._demangled += "char8_t";
//         ++self._mangled;
//         break;
//       case 's':
//         self._demangled += "char16_t";
//         ++self._mangled;
//         break;
//       case 'i':
//         self._demangled += "char32_t";
//         ++self._mangled;
//         break;
//       case 'h':
//         self._demangled += "_Float16";
//         ++self._mangled;
//         break;
//       default:
//         if (self._mangled[3] == '6') {
//           self._demangled += "_Float16";
//           self._mangled += "DF16_"_sv.len() - 1;
//         } else if (self._mangled[2] == '3') {
//           self._demangled += "_Float32";
//           self._mangled += "DF32_"_sv.len() - 1;
//         } else if (self._mangled[2] == '6') {
//           self._demangled += "_Float64";
//           self._mangled += "DF64_"_sv.len() - 1;
//         } else if (self._mangled[2] == '1') {
//           self._demangled += "_Float128";
//           self._mangled += "DF128_"_sv.len() - 1;
//         }
//         if (self._mangled[4] == 'x') {
//           self._demangled += 'x';
//           ++self._mangled;
//         }
//       }
//       break;
//     default:
//       break;
//     }
//     ++self._mangled;
//   }
//
//   bool skip(this Demangler& self, char chr) noexcept {
//     if (*self._mangled == chr) {
//       ++self._mangled;
//       return true;
//     }
//     return false;
//   }
//
//   bool skip(this Demangler& self, ranges::StringView str) noexcept {
//     if (ranges::StringView(self._mangled, self._mangled + str.len()) == str)
//     {
//       self._mangled += str.len();
//       return true;
//     }
//     return false;
//   }
//
// private:
//   containers::String _demangled;
//   struct Range {
//     alignas(16) usize begin;
//     usize end;
//   };
//   containers::Vector<Range> _substitutes;
//   containers::Vector<usize> _substitute_beginings;
//   containers::Vector<Range> _template_args;
//   char const*               _mangled = nullptr;
//
//   usize _template_nesting_level = 0;
//
//   bool _has_templates = false;
// };
// } // namespace

containers::String demangle(ranges::StringView mangled) {
  return mangled;
  //  Demangler demangler;
  //  return demangler.demangle(mangled);
}

} // namespace yacsl::debug
