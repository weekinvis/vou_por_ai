#pragma once

#include <string>
#include <vector>

constexpr char FLAG_VERBOSO = 'v';
constexpr char FLAG_NAO_RECOMPILAR = 'n';
constexpr char FLAG_AJUDA = 'h';
constexpr char FLAG_SO_COMPILAR = 'c';

constexpr double LIMITE_TEMPO_PADRAO = 1.0;

enum class linguagem
{
    C,
    CPP,
    PYTHON,
    JAVA
};

struct opcoes
{
    std::string arquivo;
    std::string diretorio_testes;
    linguagem lingua = linguagem::C;
    double limite_tempo = LIMITE_TEMPO_PADRAO;
    bool verboso = false;
    bool nao_recompilar = false;
    bool so_compilar = false;
    bool ajuda = false;
};

opcoes interpretar_argumentos(const std::vector<std::string>& argumentos);
