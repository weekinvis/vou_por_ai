#include "linguagem.h"
#include "log.h"
#include "processo.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;

static std::string nome_base(const opcoes& config)
{
    return fs::path(config.arquivo).stem().string();
}

static std::string caminho_executavel(const opcoes& config)
{
    return fs::absolute(nome_base(config) + ".out").string();
}

static std::string pasta_classes_java(const opcoes& config)
{
    return fs::absolute(nome_base(config) + ".classes").string();
}

static std::vector<std::string> comando_de_compilacao(const opcoes& config)
{
    switch(config.lingua)
    {
        case linguagem::C:
            return {"gcc", "-O2", "-static", "-o", caminho_executavel(config), config.arquivo, "-lm"};
        case linguagem::CPP:
            return {"g++", "-std=c++20", "-static", "-O2", "-o", caminho_executavel(config), config.arquivo};
        case linguagem::JAVA:
            return {"javac", "-d", pasta_classes_java(config), config.arquivo};
        case linguagem::PYTHON:
            return {};
    }

    return {};
}

static void verificar_programa_compilado(const opcoes& config)
{
    switch(config.lingua)
    {
        case linguagem::C:
        case linguagem::CPP:
            if(!fs::exists(caminho_executavel(config)))
            {
                throw std::runtime_error("Executavel '" + caminho_executavel(config) + "' nao encontrado. Rode sem -n para compilar.");
            }
            break;
        case linguagem::JAVA:
            if(!fs::is_directory(pasta_classes_java(config)))
            {
                throw std::runtime_error("Classes '" + pasta_classes_java(config) + "' nao encontradas. Rode sem -n para compilar.");
            }
            break;
        case linguagem::PYTHON:
            break;
    }
}

std::string nome_da_linguagem(linguagem lingua)
{
    switch(lingua)
    {
        case linguagem::C:      return "C";
        case linguagem::CPP:    return "C++";
        case linguagem::PYTHON: return "Python";
        case linguagem::JAVA:   return "Java";
    }

    return "";
}

std::vector<std::string> comando_de_execucao(const opcoes& config)
{
    switch(config.lingua)
    {
        case linguagem::C:
        case linguagem::CPP:
            return {caminho_executavel(config)};
        case linguagem::PYTHON:
            return {"python3", config.arquivo};
        case linguagem::JAVA:
            return {"java", "-cp", pasta_classes_java(config), nome_base(config)};
    }

    return {};
}

void preparar_programa(const opcoes& config)
{
    if(!fs::exists(config.arquivo))
    {
        throw std::runtime_error("Arquivo nao encontrado: " + config.arquivo);
    }

    log_info(config, "Linguagem:", nome_da_linguagem(config.lingua));

    const std::vector<std::string> comando = comando_de_compilacao(config);

    if(comando.empty())
    {
        log_info(config, "Linguagem interpretada, nada a compilar.");
        return;
    }

    if(config.nao_recompilar)
    {
        std::cout << "Pulando etapa de compilacao..." << std::endl << std::endl;
        verificar_programa_compilado(config);
        return;
    }

    std::cout << "Compilando... ";
    executar_ate_o_fim(comando);
    std::cout << "ok." << std::endl << std::endl;

    log_info(config, "Compilacao encerrada com sucesso!");
}
