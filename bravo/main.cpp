#include "args.h"
#include "erro.h"
#include "juiz.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

static std::string repetir(const std::string& texto, size_t vezes)
{
    std::string resultado;

    for(size_t i = 0; i < vezes; i++) resultado += texto;

    return resultado;
}

static void imprimir_caixa(std::ostream& saida, const std::vector<std::string>& linhas)
{
    size_t largura = 0;

    for(const std::string& linha : linhas) largura = std::max(largura, linha.size());

    largura += 2;

    saida << "╔" << repetir("═", largura) << "╗\n";

    for(size_t i = 0; i < linhas.size(); i++)
    {
        saida << "║ " << linhas[i] << std::string(largura - linhas[i].size() - 1, ' ') << "║\n";

        if(i == 0) saida << "║" << repetir("═", largura) << "║\n";
    }

    saida << "╚" << repetir("═", largura) << "╝\n" << std::endl;
}

static void imprime_tutorial()
{
    imprimir_caixa(std::cerr,
    {
        "Funcionamento:",
        "  ./bravo programa.[extensao] pasta_com_testes/ -flags (opcional)",
        "          exemplo: ./bravo main.c 2024PMTestes/ -v",
        "              digite `./bravo -h` para obter ajuda"
    });
}

static void imprime_ajuda()
{
    std::cout <<
    "./bravo programa.[extensao] pasta_com_testes/ [flags] [opcoes]\n"
    "\n"
    "Arquivos devem ser passados com extensao: .c, .cpp, .py ou .java\n"
    "Diretorios devem terminar em `/`. Exemplo: testes/\n"
    "\n"
    "Flags (podem ser combinadas, ex: -vn):\n"
    "  -h  ajuda\n"
    "  -v  imprime mensagens de execucao\n"
    "  -n  nao recompila o programa a ser testado\n"
    "  -c  apenas compila o programa, sem executar os testes\n"
    "\n"
    "Opcoes:\n"
    "  --tempo=N  limite de tempo por caso, em segundos (padrao: 1)\n"
    "\n"
    "Se o diretorio nao tiver os subtestes (1/, 2/, ...), o programa procura\n"
    "uma pasta ou um .zip chamado AAAAfFpN_programa, onde N e j, 1, 2 ou s\n"
    "(exemplo: 2024f1pj_soma.zip para soma.cpp).\n"
    "\n"
    "Codigos de saida: 0 todos os testes passaram, 1 erro, 2 algum teste falhou.\n";
}

int main(int argc, char* argv[])
{
    const std::vector<std::string> argumentos = (argc > 1) ? std::vector<std::string>(argv + 1, argv + argc)
                                                           : std::vector<std::string>();

    try
    {
        const opcoes config = interpretar_argumentos(argumentos);

        if(config.ajuda)
        {
            imprime_ajuda();
            return SUCESSO;
        }

        return j_main(config);

    } catch(const std::exception& erro)
    {
        std::cerr << erro.what() << std::endl;
        imprime_tutorial();
        return ERRO_COMUM;
    }
}
