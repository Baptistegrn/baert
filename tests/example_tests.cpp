#include "baertgame/dummy.hpp"

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

// make sure it works
TEST_CASE("Add works correctly", "[math]")
{
    REQUIRE(baertgame::Add(2, 3) == 5);
}

// benchmark it
TEST_CASE("Add benchmark", "[math][benchmark]")
{
    BENCHMARK("Add benchmark")
    {
        return baertgame::Add(2, 3);
    };
}
