#ifndef SIMBOLO_H
#define SIMBOLO_H

#include <string>
#include "AST.h"

struct Simbolo {
    std::string nome;
    Tipo tipo;
    int linha;
    std::string escopo;

    Simbolo(const std::string &nome = "", Tipo tipo = Tipo::INVALIDO,
            int linha = 0, const std::string &escopo = "global")
        : nome(nome), tipo(tipo), linha(linha), escopo(escopo) {}
};

#endif
