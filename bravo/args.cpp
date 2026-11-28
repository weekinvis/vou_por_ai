#include "args.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>

namespace fs = std::filesystem;

static const std::string PREFIXO_TEMPO = "--tempo=";

static bool eh_flag_curta(const std::string& argumento)
{
    return argumento.size() > 1 && argumento[0] == '-' && argumento[1] != '-';
}

static bool eh_opcao_longa(const std::string& argumento)
{
    return argumento.rfind("--", 0) == 0;
}

static bool pede_ajuda(const std::vector<std::string>& argumentos)
{
    return std::any_of(argumentos.begin(), argumentos.end(), [](const std::string& argumento)
    {
        return eh_flag_curta(argumento) && argumento.find(FLAG_AJUDA) != std::string::npos;
    });
}

static bool eh_diretorio(const std::string& argumento)
{
    std::error_code erro;
    return argumento.back() == '/' || fs::is_directory(argumento, erro);
}

static std::string com_barra_final(std::string diretorio)
{
    if(diretorio.back() != '/') diretorio += '/';
    return diretorio;
}

static std::optional<linguagem> linguagem_do_arquivo(const std::string& caminho)
{
    static const std::map<std::string, linguagem> extensoes =
    {
        {".c", linguagem::C},
        {".cpp", linguagem::CPP},
        {".py", linguagem::PYTHON},
        {".java", linguagem::JAVA}
    };

    const auto achada = extensoes.find(fs::path(caminho).extension().string());

    if(achada == extensoes.end()) return std::nullopt;

    return achada->second;
}

static double interpretar_tempo(const std::string& texto)
{
    size_t lidos = 0;
    double valor = 0.0;

    try
    {
        valor = std::stod(texto, &lidos);
    } catch(const std::exception&)
    {
        lidos = 0;
    }

    if(lidos == 0 || lidos != texto.size() || valor <= 0.0)
    {
        throw std::runtime_error("Valor invalido para --tempo: '" + texto + "'");
    }

    return valor;
}

static void aplicar_flags_curtas(opcoes& config, const std::string& argumento)
{
    for(size_t i = 1; i < argumento.size(); i++)
    {
        switch(argumento[i])
        {
            case FLAG_VERBOSO:
                config.verboso = true;
                break;
            case FLAG_NAO_RECOMPILAR:
                config.nao_recompilar = true;
                break;
            case FLAG_SO_COMPILAR:
                config.so_compilar = true;
                break;
            default:
                throw std::runtime_error(std::string("Flag desconhecida: -") + argumento[i]);
        }
    }
}

static void aplicar_opcao_longa(opcoes& config, const std::string& argumento)
{
    if(argumento.rfind(PREFIXO_TEMPO, 0) != 0)
    {
        throw std::runtime_error("Opcao desconhecida: " + argumento);
    }

    config.limite_tempo = interpretar_tempo(argumento.substr(PREFIXO_TEMPO.size()));
}

opcoes interpretar_argumentos(const std::vector<std::string>& argumentos)
{
    opcoes config;

    if(pede_ajuda(argumentos))
    {
        config.ajuda = true;
        return config;
    }

    bool tem_arquivo = false;
    bool tem_diretorio = false;

    for(const std::string& argumento : argumentos)
    {
        if(argumento.empty()) continue;

        if(eh_opcao_longa(argumento))
        {
            aplicar_opcao_longa(config, argumento);
        }
        else if(eh_flag_curta(argumento))
        {
            aplicar_flags_curtas(config, argumento);
        }
        else if(eh_diretorio(argumento))
        {
            if(tem_diretorio) throw std::runtime_error("Erro: Multiplos diretorios passados para a linha de comando!");

            config.diretorio_testes = com_barra_final(argumento);
            tem_diretorio = true;
        }
        else if(const std::optional<linguagem> lingua = linguagem_do_arquivo(argumento))
        {
            if(tem_arquivo) throw std::runtime_error("Erro: Mais de um arquivo de entrada.");

            config.arquivo = argumento;
            config.lingua = *lingua;
            tem_arquivo = true;
        }
        else
        {
            throw std::runtime_error("Argumento nao reconhecido: " + argumento);
        }
    }

    if(!tem_arquivo)
    {
        throw std::runtime_error("Erro: Nao foi possivel localizar o arquivo na linha de comando.");
    }

    if(!tem_diretorio && !config.so_compilar)
    {
        throw std::runtime_error("Erro: Nenhum diretorio foi encontrado! Passe um diretorio passando seu nome terminado em /");
    }

    return config;
}
