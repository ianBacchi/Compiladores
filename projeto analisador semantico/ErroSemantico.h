#ifndef ERRO_SEMANTICO_H
#define ERRO_SEMANTICO_H

#include <string>

struct ErroSemantico {
    int linha;
    std::string categoria;
    std::string mensagem;
    std::string identificador;

    ErroSemantico(int linha, const std::string &categoria,
                  const std::string &mensagem,
                  const std::string &identificador = "")
        : linha(linha), categoria(categoria), mensagem(mensagem),
          identificador(identificador) {}
};

#endif
