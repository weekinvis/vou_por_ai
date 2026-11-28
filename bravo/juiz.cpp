#include "juiz.h"
#include "erro.h"
#include "linguagem.h"
#include "log.h"
#include "processo.h"

#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

static constexpr int ANO_INICIO = 1999;
static constexpr int QNT_FASES = 3;
static const std::vector<std::string> NIVEIS = {"j", "1", "2", "s"};
static const std::string COMANDO_UNZIP = "unzip";
static const std::string EXTENSAO_ENTRADA = ".in";
static const std::string EXTENSAO_SOLUCAO = ".sol";

enum class veredito
{
    AC,
    WA,
    RE,
    TLE
};

struct caso_julgado
{
    veredito resultado;
    double segundos;
};

struct resumo_subteste
{
    int total = 0;
    int corretos = 0;
};

class arquivo_temporario
{
    public:
        arquivo_temporario()
        : caminho_(fs::temp_directory_path() / ("bravo_" + std::to_string(getpid()) + ".out"))
        {}

        ~arquivo_temporario()
        {
            std::error_code erro;
            fs::remove(caminho_, erro);
        }

        arquivo_temporario(const arquivo_temporario&) = delete;
        arquivo_temporario& operator=(const arquivo_temporario&) = delete;

        const fs::path& caminho() const { return caminho_; }

    private:
        fs::path caminho_;
};

static const char* descricao(veredito resultado)
{
    switch(resultado)
    {
        case veredito::AC:  return "Resposta Correta";
        case veredito::WA:  return "Resposta Errada";
        case veredito::RE:  return "Erro de execucao";
        case veredito::TLE: return "Tempo limite de execucao";
    }

    return "";
}

static std::string formatar_segundos(double segundos)
{
    std::ostringstream texto;
    texto << std::fixed << std::setprecision(3) << segundos << "s";
    return texto.str();
}

static int ano_atual()
{
    const std::time_t agora = std::time(nullptr);
    std::tm data{};
    localtime_r(&agora, &data);
    return data.tm_year + 1900;
}

static bool saidas_equivalentes(const fs::path& esperado, const fs::path& obtido)
{
    std::ifstream arquivo_esperado(esperado);
    std::ifstream arquivo_obtido(obtido);

    if(!arquivo_esperado)
    {
        throw std::runtime_error("Nao foi possivel abrir a resposta esperada: " + esperado.string());
    }

    std::string token_esperado, token_obtido;

    while(true)
    {
        const bool tem_esperado = static_cast<bool>(arquivo_esperado >> token_esperado);
        const bool tem_obtido = static_cast<bool>(arquivo_obtido >> token_obtido);

        if(tem_esperado != tem_obtido) return false;
        if(!tem_esperado) return true;
        if(token_esperado != token_obtido) return false;
    }
}

static caso_julgado julgar_caso(const opcoes& config, const std::vector<std::string>& comando,
                                const fs::path& entrada, const fs::path& resposta, const fs::path& saida)
{
    const execucao pedido = {comando, entrada, saida, config.limite_tempo, config.verboso};
    const resultado_execucao rodada = executar_com_limite(pedido);

    switch(rodada.estado)
    {
        case termino::TEMPO_ESGOTADO:
            return {veredito::TLE, rodada.segundos};
        case termino::FALHA:
            return {veredito::RE, rodada.segundos};
        case termino::NORMAL:
            break;
    }

    const bool iguais = saidas_equivalentes(resposta, saida);

    return {iguais ? veredito::AC : veredito::WA, rodada.segundos};
}

static bool contem_subtestes(const fs::path& pasta)
{
    std::error_code erro;
    return fs::is_directory(pasta / "1", erro);
}

static std::optional<fs::path> achar_subtestes_extraidos(const fs::path& pasta)
{
    if(contem_subtestes(pasta)) return pasta;

    std::error_code erro;

    for(const fs::directory_entry& entrada : fs::directory_iterator(pasta, erro))
    {
        if(entrada.is_directory() && contem_subtestes(entrada.path())) return entrada.path();
    }

    return std::nullopt;
}

static void extrair_zip(const fs::path& arquivo_zip, const fs::path& destino, const opcoes& config)
{
    log_info(config, "Zip encontrado! Extraindo", arquivo_zip.string());

    executar_ate_o_fim({COMANDO_UNZIP, "-o", "-q", arquivo_zip.string(), "-d", destino.string()});
}

static std::string nome_da_pasta(int ano, int fase, const std::string& nivel, const std::string& programa)
{
    return std::to_string(ano) + "f" + std::to_string(fase) + "p" + nivel + "_" + programa;
}

static std::optional<fs::path> buscar_pasta_testes(const opcoes& config)
{
    const fs::path base(config.diretorio_testes);
    const std::string programa = fs::path(config.arquivo).stem().string();
    const int ano_final = ano_atual();

    for(int ano = ANO_INICIO; ano <= ano_final; ano++)
    {
        for(const std::string& nivel : NIVEIS)
        {
            for(int fase = 1; fase <= QNT_FASES; fase++)
            {
                const fs::path candidata = base / nome_da_pasta(ano, fase, nivel, programa);

                log_info(config, "Testando com nome", candidata.string());

                if(fs::is_directory(candidata))
                {
                    if(const std::optional<fs::path> raiz = achar_subtestes_extraidos(candidata))
                    {
                        log_info(config, "Capturada pasta!", raiz->string());
                        return raiz;
                    }
                }

                fs::path arquivo_zip = candidata;
                arquivo_zip += ".zip";

                if(fs::is_regular_file(arquivo_zip))
                {
                    extrair_zip(arquivo_zip, candidata, config);

                    if(const std::optional<fs::path> raiz = achar_subtestes_extraidos(candidata))
                    {
                        return raiz;
                    }
                }
            }
        }
    }

    return std::nullopt;
}

static fs::path localizar_pasta_testes(const opcoes& config)
{
    const fs::path base(config.diretorio_testes);

    if(!fs::is_directory(base))
    {
        throw std::runtime_error("Diretorio de testes nao encontrado: " + config.diretorio_testes);
    }

    if(contem_subtestes(base)) return base;

    log_info(config, "Tentando obter pasta automaticamente");

    if(const std::optional<fs::path> pasta = buscar_pasta_testes(config)) return *pasta;

    throw std::runtime_error("Nao foi possivel encontrar a pasta de testes de '" +
                             fs::path(config.arquivo).stem().string() + "' em " + config.diretorio_testes);
}

static int contar_casos(const fs::path& subteste)
{
    int total = 0;

    while(fs::exists(subteste / (std::to_string(total + 1) + EXTENSAO_ENTRADA))) total++;

    return total;
}

static void imprimir_resumo_subteste(int numero, const resumo_subteste& resumo)
{
    std::cout << "Subteste " << numero << ": " << resumo.corretos << '/' << resumo.total << " casos corretos" << std::endl;
}

static resumo_subteste executar_subteste(const opcoes& config, const std::vector<std::string>& comando,
                                         const fs::path& pasta, const fs::path& saida, int numero)
{
    resumo_subteste resumo;
    resumo.total = contar_casos(pasta);

    log_info(config, "Iniciando subteste", numero, "com", resumo.total, "casos");

    for(int caso = 1; caso <= resumo.total; caso++)
    {
        const fs::path entrada = pasta / (std::to_string(caso) + EXTENSAO_ENTRADA);
        const fs::path resposta = pasta / (std::to_string(caso) + EXTENSAO_SOLUCAO);

        const caso_julgado julgamento = julgar_caso(config, comando, entrada, resposta, saida);

        log_info(config, "Caso", caso, "-", descricao(julgamento.resultado), "(" + formatar_segundos(julgamento.segundos) + ")");

        if(julgamento.resultado != veredito::AC)
        {
            imprimir_resumo_subteste(numero, resumo);
            std::cout << "  Encerrado no caso " << caso << ": " << descricao(julgamento.resultado) << std::endl;
            return resumo;
        }

        resumo.corretos++;
    }

    imprimir_resumo_subteste(numero, resumo);
    return resumo;
}

static bool executar_testes(const opcoes& config)
{
    log_info(config, "Recolhendo ultimos dados...");

    const fs::path pasta = localizar_pasta_testes(config);
    const std::vector<std::string> comando = comando_de_execucao(config);
    const arquivo_temporario saida;

    log_info(config, "Pasta de testes:", pasta.string());
    log_info(config, "Iniciando testes agora!");

    int total = 0;
    int corretos = 0;

    for(int numero = 1; fs::is_directory(pasta / std::to_string(numero)); numero++)
    {
        const resumo_subteste resumo = executar_subteste(config, comando, pasta / std::to_string(numero), saida.caminho(), numero);

        total += resumo.total;
        corretos += resumo.corretos;

        std::cout << std::endl;
    }

    if(total == 0)
    {
        throw std::runtime_error("Nenhum caso de teste encontrado em " + pasta.string());
    }

    if(corretos == total)
    {
        std::cout << "Essa submissao acertou todos os " << total << " testes." << std::endl;
    } else
    {
        std::cout << "Essa submissao acertou " << corretos << " de " << total << " testes." << std::endl;
    }

    return corretos == total;
}

int j_main(const opcoes& config)
{
    try
    {
        if(!config.so_compilar && !fs::is_directory(config.diretorio_testes))
        {
            throw std::runtime_error("Diretorio de testes nao encontrado: " + config.diretorio_testes);
        }

        preparar_programa(config);

        if(config.so_compilar) return SUCESSO;

        return executar_testes(config) ? SUCESSO : REPROVADO;

    } catch(const std::exception& erro)
    {
        std::cerr << erro.what() << std::endl;
        return ERRO_COMUM;
    }
}
