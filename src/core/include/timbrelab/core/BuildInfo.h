#pragma once

#include <string_view>

namespace timbrelab::core
{
    /** Versão do projeto, definida no CMakeLists.txt raiz. */
    std::string_view projectVersion() noexcept;
}
