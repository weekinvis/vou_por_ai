#pragma once

#include "args.h"

#include <string>
#include <vector>

std::string nome_da_linguagem(linguagem lingua);
std::vector<std::string> comando_de_execucao(const opcoes& config);
void preparar_programa(const opcoes& config);
