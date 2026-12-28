// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <gtest/gtest.h>
#include <mcs/nonstd/scope.hpp>
#include <mcs/testing/random/Test.hpp>
#include <mcs/testing/random/unique_values.hpp>
#include <mcs/testing/random/value/integral.hpp>
#include <mcs/testing/require_exception.hpp>
#include <vector>

namespace mcs::nonstd
{
  struct ScopeR : public testing::random::Test
  {
  private:
    auto two_unique_random_int()
    {
      auto random_int {testing::random::value<int>{}};
      return testing::random::unique_values<int> (random_int, 2ul);
    }
    int _i;
    int const _j;

    ScopeR (std::vector<int> xs)
      : _i {xs.at (0)}
      , _j {xs.at (1)}
    {}

  public:
    ScopeR()
      : ScopeR {two_unique_random_int()}
    {}

    [[nodiscard]] auto assign_j_to_i() noexcept
    {
      return [&]() noexcept { return _i = _j; };
    }

    [[nodiscard]] auto assigned() const noexcept
    {
      return _i == _j;
    }

    template<typename MakeScope>
      auto on_normal_exit (MakeScope make_scope, bool release) -> void
    {
      auto scope {make_scope (assign_j_to_i())};

      if (release)
      {
        scope.release();
      }
    }

    template<typename MakeScope>
      auto on_exception (MakeScope make_scope, bool release) -> void
    {
      struct Error{};

      testing::require_exception
        ( [&]
          {
            auto scope {make_scope (assign_j_to_i())};

            if (release)
            {
              scope.release();
            }

            throw Error{};
          }
        , testing::assert_type<Error>()
        );
    }
  };

  TEST_F (ScopeR, scope_exit_is_called_on_happy_path_when_not_released)
  {
    ASSERT_FALSE (assigned());
    on_normal_exit (make_scope_exit<decltype (assign_j_to_i())>, false);
    ASSERT_TRUE (assigned());
  }
  TEST_F (ScopeR, scope_success_is_called_on_happy_path_when_not_released)
  {
    ASSERT_FALSE (assigned());
    on_normal_exit (make_scope_success<decltype (assign_j_to_i())>, false);
    ASSERT_TRUE (assigned());
  }
  TEST_F (ScopeR, scope_fail_is_not_called_on_happy_path_when_not_released)
  {
    ASSERT_FALSE (assigned());
    on_normal_exit (make_scope_fail<decltype (assign_j_to_i())>, false);
    ASSERT_FALSE (assigned());
  }

  TEST_F (ScopeR, scope_exit_is_called_on_error_path_when_not_released)
  {
    ASSERT_FALSE (assigned());
    on_exception (make_scope_exit<decltype (assign_j_to_i())>, false);
    ASSERT_TRUE (assigned());
  }
  TEST_F (ScopeR, scope_success_is_not_called_on_error_path_when_not_released)
  {
    ASSERT_FALSE (assigned());
    on_exception (make_scope_success<decltype (assign_j_to_i())>, false);
    ASSERT_FALSE (assigned());
  }
  TEST_F (ScopeR, scope_fail_is_called_on_error_path_when_not_released)
  {
    ASSERT_FALSE (assigned());
    on_exception (make_scope_fail<decltype (assign_j_to_i())>, false);
    ASSERT_TRUE (assigned());
  }

  TEST_F (ScopeR, scope_exit_is_not_called_on_happy_path_when_released)
  {
    ASSERT_FALSE (assigned());
    on_normal_exit (make_scope_exit<decltype (assign_j_to_i())>, true);
    ASSERT_FALSE (assigned());
  }
  TEST_F (ScopeR, scope_success_is_not_called_on_happy_path_when_released)
  {
    ASSERT_FALSE (assigned());
    on_normal_exit (make_scope_success<decltype (assign_j_to_i())>, true);
    ASSERT_FALSE (assigned());
  }
  TEST_F (ScopeR, scope_fail_is_not_called_on_happy_path_when_released)
  {
    ASSERT_FALSE (assigned());
    on_normal_exit (make_scope_fail<decltype (assign_j_to_i())>, true);
    ASSERT_FALSE (assigned());
  }

  TEST_F (ScopeR, scope_exit_is_not_called_on_error_path_when_released)
  {
    ASSERT_FALSE (assigned());
    on_exception (make_scope_exit<decltype (assign_j_to_i())>, true);
    ASSERT_FALSE (assigned());
  }
  TEST_F (ScopeR, scope_success_is_not_called_on_error_path_when_released)
  {
    ASSERT_FALSE (assigned());
    on_exception (make_scope_success<decltype (assign_j_to_i())>, true);
    ASSERT_FALSE (assigned());
  }
  TEST_F (ScopeR, scope_fail_is_not_called_on_error_path_when_released)
  {
    ASSERT_FALSE (assigned());
    on_exception (make_scope_fail<decltype (assign_j_to_i())>, true);
    ASSERT_FALSE (assigned());
  }
}
