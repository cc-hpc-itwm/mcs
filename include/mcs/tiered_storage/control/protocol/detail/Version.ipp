// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

namespace mcs::tiered_storage::control::protocol
{
  constexpr Version::Version (std::uint64_t value) noexcept
    : _value {value}
  {}
}

namespace fmt
{
  template<typename ParseContext>
    constexpr auto
      formatter<mcs::tiered_storage::control::protocol::Version>::parse
        ( ParseContext& context
        )
  {
    return context.begin();
  }

  template<typename FormatContext>
    constexpr auto
      formatter<mcs::tiered_storage::control::protocol::Version>::format
        ( mcs::tiered_storage::control::protocol::Version const& version
        , FormatContext& context
        ) const -> decltype (context.out())
  {
    return fmt::format_to (context.out(), "{}", version._value);
  }
}
