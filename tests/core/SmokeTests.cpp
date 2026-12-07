#include <catch2/catch_test_macros.hpp>

#include "timbrelab/core/BuildInfo.h"

TEST_CASE ("biblioteca do núcleo é ligada aos testes e expõe a versão do projeto")
{
    CHECK_FALSE (timbrelab::core::projectVersion().empty());
}
