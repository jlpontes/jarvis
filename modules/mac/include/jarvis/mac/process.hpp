#pragma once

#include <functional>
#include <string>
#include <vector>

namespace jarvis::mac {

struct RunResult {
    int exit_code = -1;
    std::string output;  // o que o programa escreveu na saída padrão
};

// Quem executa um programa. Nos testes, trocamos por uma função falsa: nada mexe no Mac de verdade.
using Runner = std::function<RunResult(const std::vector<std::string>& argv)>;

// Executa argv[0] (caminho completo) com os argumentos dados, SEM passar por um shell:
// nenhum texto vindo de fora consegue virar comando.
RunResult run_program(const std::vector<std::string>& argv);

}  // namespace jarvis::mac
