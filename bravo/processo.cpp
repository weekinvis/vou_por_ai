#include "processo.h"

#include <cerrno>
#include <chrono>
#include <csignal>
#include <fcntl.h>
#include <iostream>
#include <stdexcept>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

static constexpr int CODIGO_FALHA_EXEC = 127;
static constexpr int CODIGO_FALHA_ARQUIVO = 126;
static constexpr rlim_t LIMITE_BYTES_SAIDA = 256ULL * 1024 * 1024;
static constexpr useconds_t INTERVALO_ESPERA_US = 1000;

static std::vector<char*> montar_argv(const std::vector<std::string>& comando)
{
    std::vector<char*> ponteiros;
    ponteiros.reserve(comando.size() + 1);

    for(const std::string& parte : comando)
    {
        ponteiros.push_back(const_cast<char*>(parte.c_str()));
    }

    ponteiros.push_back(nullptr);
    return ponteiros;
}

static int esperar_processo(pid_t pid)
{
    int status = 0;

    while(waitpid(pid, &status, 0) == -1)
    {
        if(errno != EINTR) throw std::runtime_error("Erro em waitpid().");
    }

    return status;
}

[[noreturn]] static void iniciar_filho(const execucao& pedido, std::vector<char*>& argv)
{
    setpgid(0, 0);

    const int entrada = open(pedido.entrada.c_str(), O_RDONLY);
    const int saida = open(pedido.saida.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if(entrada < 0 || saida < 0) _exit(CODIGO_FALHA_ARQUIVO);

    dup2(entrada, STDIN_FILENO);
    dup2(saida, STDOUT_FILENO);
    close(entrada);
    close(saida);

    if(!pedido.mostrar_erros)
    {
        const int nulo = open("/dev/null", O_WRONLY);

        if(nulo >= 0)
        {
            dup2(nulo, STDERR_FILENO);
            close(nulo);
        }
    }

    const rlimit limite_saida = {LIMITE_BYTES_SAIDA, LIMITE_BYTES_SAIDA};
    setrlimit(RLIMIT_FSIZE, &limite_saida);

    execvp(argv[0], argv.data());
    _exit(CODIGO_FALHA_EXEC);
}

static resultado_execucao aguardar_com_limite(pid_t pid, double limite_tempo, int& codigo_saida)
{
    using relogio = std::chrono::steady_clock;

    const auto inicio = relogio::now();
    int status = 0;
    codigo_saida = -1;

    while(true)
    {
        const pid_t terminou = waitpid(pid, &status, WNOHANG);
        const double segundos = std::chrono::duration<double>(relogio::now() - inicio).count();

        if(terminou == pid)
        {
            if(WIFEXITED(status)) codigo_saida = WEXITSTATUS(status);

            if(segundos > limite_tempo) return {termino::TEMPO_ESGOTADO, segundos};

            return {codigo_saida == 0 ? termino::NORMAL : termino::FALHA, segundos};
        }

        if(terminou < 0 && errno != EINTR) throw std::runtime_error("Erro em waitpid().");

        if(segundos > limite_tempo)
        {
            kill(-pid, SIGKILL);
            esperar_processo(pid);
            return {termino::TEMPO_ESGOTADO, segundos};
        }

        usleep(INTERVALO_ESPERA_US);
    }
}

void executar_ate_o_fim(const std::vector<std::string>& comando)
{
    std::vector<char*> argv = montar_argv(comando);
    std::cout << std::flush;

    const pid_t pid = fork();

    if(pid < 0) throw std::runtime_error("fork falhou.");

    if(pid == 0)
    {
        execvp(argv[0], argv.data());
        _exit(CODIGO_FALHA_EXEC);
    }

    const int status = esperar_processo(pid);
    const std::string& nome = comando.front();

    if(WIFSIGNALED(status))
    {
        throw std::runtime_error("'" + nome + "' terminou por sinal " + std::to_string(WTERMSIG(status)) + ".");
    }

    const int codigo = WEXITSTATUS(status);

    if(codigo == CODIGO_FALHA_EXEC)
    {
        throw std::runtime_error("Nao foi possivel executar '" + nome + "'. Ele esta instalado?");
    }

    if(codigo != 0)
    {
        throw std::runtime_error("'" + nome + "' falhou com codigo " + std::to_string(codigo) + ".");
    }
}

resultado_execucao executar_com_limite(const execucao& pedido)
{
    std::vector<char*> argv = montar_argv(pedido.comando);
    std::cout << std::flush;

    const pid_t pid = fork();

    if(pid < 0) throw std::runtime_error("fork falhou.");

    if(pid == 0) iniciar_filho(pedido, argv);

    setpgid(pid, pid);

    int codigo_saida = -1;
    const resultado_execucao resultado = aguardar_com_limite(pid, pedido.limite_tempo, codigo_saida);

    if(codigo_saida == CODIGO_FALHA_EXEC || codigo_saida == CODIGO_FALHA_ARQUIVO)
    {
        throw std::runtime_error("Nao foi possivel iniciar '" + pedido.comando.front() + "' (codigo " + std::to_string(codigo_saida) + ").");
    }

    return resultado;
}
