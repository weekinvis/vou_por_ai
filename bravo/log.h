#pragma once

#include "args.h"

#include <iostream>

template <typename... Partes>
void log_info(const opcoes& config, const Partes&... partes)
{
    if(!config.verboso) return;

    std::cout << "[]";
    ((std::cout << ' ' << partes), ...);
    std::cout << std::endl;
}
