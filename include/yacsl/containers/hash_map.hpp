#pragma once

#include "yacsl/compiler/attributes.hpp"
#include "yacsl/containers/hash.hpp"
#include "yacsl/containers/option.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/containers/union.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/debug/panic.hpp"
#include "yacsl/fmt/format_string.hpp"
#include "yacsl/fmt/format_string_parser.hpp"
#include "yacsl/fmt/formatter.hpp"
#include "yacsl/memory/allocator_type.hpp"
#include "yacsl/memory/arena.hpp"
#include "yacsl/memory/lifetimes.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/meta/qualifiers.hpp"
#include "yacsl/meta/tagged_type.hpp"
#include "yacsl/ranges/initializer_list.hpp"
#include "yacsl/utils/nil.hpp"

namespace yacsl {

namespace containers {

template <typename K, typename V, usize N = 0,
          memory::AllocatorType A = memory::MainArenaAllocator,
          HashType<K>           H = Hash<K, usize>, typename SizeT = usize>
class HashMap {
public:
  constexpr HashMap() noexcept = default;
  constexpr explicit HashMap(SizeT capacity, A const& allocator = A()) noexcept
      : _nodes(capacity, utils::NIL, allocator) {}

  struct Pair {
    template <meta::MaybeCVRef<K> KF, typename... Args>
    constexpr Pair(KF&& key_ref, Args&&... args) noexcept
        : key(memory::forward<KF>(key_ref)),
          value(memory::forward<Args>(args)...) {}

    constexpr Pair(K&& key, V&& value) noexcept
        : key(memory::move(key)), value(memory::move(value)) {}
    K key;
    V value;
  };

  template <meta::RangeOf<Pair> R> constexpr HashMap(R const& range) noexcept {
    for (auto const& pair : range) {
      insert(pair.key, pair.value);
    }
  }

  constexpr HashMap(ranges::InitializerList<Pair> range) noexcept {
    for (auto const& pair : range) {
      insert(pair.key, pair.value);
    }
  }

  template <meta::MaybeCVRef<K> KF, typename... Args>
  constexpr Result<V&, V&> try_insert(this HashMap& self, KF&& key,
                                      Args&&... args) {
    auto existing = self.get_node(key);
    if (existing.is_value()) {
      return Result<V&, V&>::new_error(
          existing.value_unchecked().template get_unchecked<Pair>().value);
    }

    ++self._pair_count;
    if (self._pair_count >= self._nodes.len() * 2 / 3) {
      self.rehash(self._pair_count * 2);
    }
    auto start_index = static_cast<SizeT>(self._hash(key)) % self._nodes.len();

    for (auto i = start_index; i < start_index + self._nodes.len(); ++i) {
      Node& node = self._nodes[i % self._nodes.len()];
      if (!node.template is_a<Pair>()) {
        Pair& pair = node.template emplace<Pair>(
            memory::forward<KF>(key), memory::forward<Args>(args)...);
        return Result<V&, V&>::new_value(pair.value);
      }
    }
    debug::unreachable("");
  }

  template <meta::MaybeCVRef<K> KF, typename... Args>
  constexpr V& insert(this HashMap& self, KF&& key, Args&&... args) {
    return self
        .try_insert(memory::forward<KF>(key), memory::forward<Args>(args)...)
        .value();
  }
  template <meta::MaybeCVRef<K> KF, typename... Args>
  constexpr V& insert_unchecked(this HashMap& self, KF&& key, Args&&... args) {
    return self
        .try_insert(memory::forward<KF>(key), memory::forward<Args>(args)...)
        .value_unchecked();
  }

  constexpr Option<V> try_remove(this HashMap& self, K const& key) noexcept {
    Option<Node&> nodeopt = self.get_node(key);
    if (nodeopt.is_nil() || !nodeopt.value_unchecked().template is_a<Pair>()) {
      return utils::NIL;
    }
    Node& node    = nodeopt.value_unchecked();
    V     removed = memory::move(node.template get_unchecked<Pair>().value);
    node          = Tombstone{};
    --self._pair_count;
    return removed;
  }
  constexpr V remove(this HashMap& self, K const& key) noexcept {
    Node& node    = self.get_node(key).value();
    V     removed = memory::move(node.template get<Pair>().value);
    node          = Tombstone{};
    --self._pair_count;
    return removed;
  }
  constexpr V remove_unchecked(this HashMap& self, K const& key) noexcept {
    Node& node    = self.get_node(key).value_unchecked();
    V     removed = memory::move(node.template get<Pair>().value);
    node          = Tombstone{};
    --self._pair_count;
    return removed;
  }

  [[nodiscard]] constexpr SizeT capacity(this HashMap const& self) noexcept {
    return self._nodes.len();
  }

  [[nodiscard]] constexpr auto pair_count(this HashMap const& self) noexcept {
    return self._pair_count;
  }

  constexpr void rehash(this HashMap& self, SizeT new_size) {
    auto nodes       = memory::move(self._nodes);
    self._nodes      = Nodes(new_size, utils::NIL);
    self._pair_count = 0;
    for (Node& node : nodes) {
      if (node.template is_a<Pair>()) {
        Pair& pair = node.template get_unchecked<Pair>();
        self.insert(memory::move(pair.key), memory::move(pair.value));
      }
    }
  }

  template <typename Self>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  constexpr Option<meta::CopyCVRef<Self, V>> get_option(this Self&& self,
                                                        K const& key) noexcept {
    return memory::forward<Self>(self).get_node(key).transform(
        [](meta::CopyCVRef<Self, Node> node) -> meta::CopyCVRef<Self, V> {
          return memory::forward<meta::CopyCVRef<Self, V>>(
              node.template get_unchecked<Pair>().value);
        });
  }

  template <typename Self>
  constexpr meta::CopyCVRef<Self, V> get(this Self&& self,
                                         K const&    key) noexcept {
    return memory::forward<Self>(self).get_option(key).value();
  }

  template <typename Self>
  constexpr meta::CopyCVRef<Self, V> get_unchecked(this Self&& self,
                                                   K const&    key) noexcept {
    return memory::forward<Self>(self).get_option(key).value_unchecked();
  }

  constexpr bool contains(this HashMap const& self, K const& key) noexcept {
    return self.get_node(key).is_value();
  }

  template <typename Self> constexpr auto begin(this Self&& self) noexcept {
    for (auto& node : self._nodes) {
      if (node.template is_a<Pair>()) {
        return Iterator<Self&&>(memory::forward<Self>(self), &node);
      }
    }
    return Iterator<Self&&>(memory::forward<Self>(self), self._nodes.end());
  }

  template <typename Self> constexpr auto end(this Self&& self) noexcept {
    return Iterator<Self&&>(memory::forward<Self>(self), self._nodes.end());
  }

  constexpr bool operator==(this HashMap const& self,
                            HashMap const&      other) noexcept {
    if (self._pair_count != other._pair_count) {
      return false;
    }
    for (auto const& [key, value] : self) {
      if (other.get_option(key) != value) {
        return false;
      }
    }
    return true;
  }

private:
  using Tombstone = meta::TaggedType<"Tombstone">;
  using Node      = Union<Pair, Tombstone>;
  using Nodes     = Vector<Node, N, A, SizeT>;

  template <typename Self>
  constexpr Option<meta::CopyCVRef<Self&&, Node>>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  get_node(this Self&& self, K const& key) noexcept {
    auto start_index = static_cast<SizeT>(self._hash(key)) % self._nodes.len();
    for (auto i = start_index; i < start_index + self._nodes.len(); ++i) {
      auto   index = i % self._nodes.len();
      auto&& node  = self._nodes[index];
      if (node.template is_a<Pair>()) {
        auto&& pair = node.template get_unchecked<Pair>();
        if (pair.key == key) {
          return memory::forward<meta::CopyCVRef<Self, Node>>(node);
        }
      } else if (!node.template is_a<Tombstone>()) {
        return utils::NIL;
      }
    }
    return utils::NIL;
  }

public:
  template <typename Map> class Iterator {
  public:
    constexpr explicit Iterator(Map map, Node* ptr) noexcept
        : _ptr(ptr), _end(map._nodes.end()) {}

    constexpr bool operator==(this Iterator, Iterator) noexcept = default;

    constexpr meta::CopyCVRef<Map, Pair>
    operator*(this Iterator self) noexcept {
      return self._ptr->template get_unchecked<Pair>();
    }

    template <typename Self> Self&& operator++(this Self&& self) noexcept {
      ++self._ptr;
      while (self._ptr != self._end && !self._ptr->template is_a<Pair>()) {
        ++self._ptr;
      }
      return memory::forward<Self>(self);
    }

  private:
    meta::CopyCV<Map, Node>* _ptr;
    meta::CopyCV<Map, Node>* _end;
  };

private:
  Nodes                     _nodes      = Nodes(16, utils::NIL);
  SizeT                     _pair_count = 0;
  YACSL_NO_UNIQUE_ADDRESS H _hash;
};

} // namespace containers

namespace fmt {
template <typename K, typename V, usize N, typename A, typename H,
          typename SizeT>
class Formatter<containers::HashMap<K, V, N, A, H, SizeT>> {
public:
  constexpr char const* parse(this Formatter& /*self*/,
                              char const* fmt) noexcept {
    auto parser = FormatStringParser(fmt);
    return parser.end_parse();
  }

  void format(this Formatter const& /*self*/, containers::String* buf,
              containers::HashMap<K, V, N, A, H, SizeT> const& map) noexcept {
    *buf += '{';
    auto it = map.begin();

    if (it != map.end()) {
      auto const& [key1, value1] = *it;

      format_to(buf, "{}: {}", key1, value1);

      for (++it; it != map.end(); ++it) {
        auto const& [key, value] = *it;
        format_to(buf, ", {}: {}", key, value);
      }
    }

    *buf += '}';
  }
};
} // namespace fmt

} // namespace yacsl
