// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <filesystem>
#include <functional>
#include <mcs/tiered_storage/service/batch/error/MustNotBeEmpty.hpp>
#include <mcs/tiered_storage/service/batch/error/MustNotContainDuplicates.hpp>
#include <mcs/tiered_storage/service/detail/BatchValidationAccess.fwd.hpp>
#include <type_traits>
#include <unordered_set>
#include <utility>

namespace mcs::tiered_storage::service
{
  namespace detail
  {
    struct BatchValidationAccess
    {
      template<typename Range>
        static auto validate (Range const& range) -> void
      {
        if (range.size() == 0UL)
        {
          throw batch::error::MustNotBeEmpty{};
        }

        auto paths {std::unordered_set<std::filesystem::path>{}};
        paths.reserve (range.size());

        std::ranges::for_each
          ( range
          , [&] (auto const& value)
            {
              auto const& location
                ( std::invoke
                  ( [&]() noexcept -> artifact::Path const&
                    {
                      if constexpr ( std::is_same_v< artifact::Path const&
                                                   , decltype (value)
                                                   >
                                    )
                      {
                        return value;
                      }
                      else
                      {
                        return std::get<artifact::Path const> (value);
                      }

                      __builtin_unreachable();
                    }
                  ).path().lexically_normal()
                );

              if (!paths.emplace (location).second)
              {
                throw batch::error::MustNotContainDuplicates{};
              }
            }
          );
      }
    };
  }

  template<typename Storage>
    Batch<Storage>::Batch (Storage storage)
      : _storage {std::move (storage)}
  {
    detail::BatchValidationAccess::validate (_storage);
  }

  template<typename Storage>
    Batch<Storage>::Batch
      ( std::initializer_list<typename Storage::value_type> values
      )
        : _storage
          { std::invoke
            ( [&]
              {
                detail::BatchValidationAccess::validate (values);

                return values;
              }
            )
          }
  {}

  template<typename Storage>
    auto Batch<Storage>::storage() const noexcept -> Storage const&
  {
    return _storage;
  }
}
