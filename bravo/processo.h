#pragma once

#include <filesystem>
#include <string>
#include <vector>

enum class termino
{
    NORMAL,
    FALHA,
    TEMPO_ESGOTADO
};

struct execucao
{
    std::vector<std::string> comando;
    std::filesystem::path entrada;
    std::filesystem::path saida;
    double limite_tempo;
    bool mostrar_erros;
};

struct resultado_execucao
{
    termino estado;
    double segundos;
};

void executar_ate_o_fim(const std::vector<std::string>& comando);
resultado_execucao executar_com_limite(const execucao& pedido);
