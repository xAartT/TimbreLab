#include <catch2/catch_test_macros.hpp>

#include "support/ExpectedMacros.h"
#include "timbrelab/core/Macros.h"

using namespace timbrelab;

TEST_CASE ("catálogo de macros tem as 9 macros do host com IDs, nomes, faixas e defaults, em ordem")
{
    const auto catalog = core::macroCatalog();

    REQUIRE (catalog.size() == test::kExpectedMacros.size());

    for (std::size_t i = 0; i < catalog.size(); ++i)
    {
        const auto& expected = test::kExpectedMacros[i];
        INFO ("posição " << i << ", esperado " << expected.id);
        CHECK (catalog[i].id == expected.id);
        CHECK (catalog[i].name == expected.name);
        CHECK (catalog[i].minValue == expected.minValue);
        CHECK (catalog[i].maxValue == expected.maxValue);
        CHECK (catalog[i].defaultValue == expected.defaultValue);
    }
}
