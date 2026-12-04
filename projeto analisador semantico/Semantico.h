#ifndef SEMANTICO_H
#define SEMANTICO_H

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "AST.h"
#include "TabelaSimbolos.h"
#include "ErroSemantico.h"

class Semantico {
private:
    TabelaSimbolos tabela;
    std::vector<ErroSemantico> erros;

    std::string nomeTipo(Tipo tipo) const {
        switch (tipo) {
            case Tipo::INTEGER: return "INTEGER";
            case Tipo::FLOAT: return "FLOAT";
            case Tipo::CADEIA: return "CADEIA";
            case Tipo::BOOLEANO: return "BOOLEANO";
            default: return "INVALIDO";
        }
    }

    void adicionar(int linha, const std::string &categoria,
                   const std::string &mensagem,
                   const std::string &identificador = "") {
        erros.push_back(ErroSemantico(linha, categoria, mensagem, identificador));
    }

    Tipo analisarArith(const AstArith *expr) {
        if (!expr) return Tipo::INVALIDO;
        if (const AstLitInt *n = dynamic_cast<const AstLitInt *>(expr)) {
            char *fim = nullptr;
            errno = 0;
            long valor = std::strtol(n->texto.c_str(), &fim, 10);
            if (errno == ERANGE || *fim != '\0' ||
                valor < std::numeric_limits<int>::min() ||
                valor > std::numeric_limits<int>::max()) {
                adicionar(n->linha, "overflow",
                          "Literal inteiro excede o intervalo permitido.", n->texto);
                return Tipo::INVALIDO;
            }
            return Tipo::INTEGER;
        }
        if (const AstLitReal *n = dynamic_cast<const AstLitReal *>(expr)) {
            char *fim = nullptr;
            errno = 0;
            double valor = std::strtod(n->texto.c_str(), &fim);
            if (errno == ERANGE || *fim != '\0' || !std::isfinite(valor) ||
                valor > std::numeric_limits<float>::max() ||
                valor < -std::numeric_limits<float>::max()) {
                adicionar(n->linha, "overflow",
                          "Literal real excede o intervalo permitido.", n->texto);
                return Tipo::INVALIDO;
            }
            // Um REAL do GYH usa precisao de float.
            std::string inteiro = n->texto.substr(0, n->texto.find('.'));
            std::string fracao = n->texto.substr(n->texto.find('.') + 1);
            if (fracao.size() > 7) {
                adicionar(n->linha, "overflow",
                          "Literal real excede a precisao permitida.", n->texto);
                return Tipo::INVALIDO;
            }
            return Tipo::FLOAT;
        }
        if (dynamic_cast<const AstLitCadeia *>(expr)) {
            return Tipo::CADEIA;
        }
        if (const AstVarExpr *v = dynamic_cast<const AstVarExpr *>(expr)) {
            const Simbolo *simbolo = tabela.consultar(v->nome);
            if (!simbolo) {
                adicionar(v->linha, "variavel nao declarada",
                          "Variavel \"" + v->nome + "\" nao foi declarada.", v->nome);
                return Tipo::INVALIDO;
            }
            return simbolo->tipo;
        }
        if (const AstUnario *u = dynamic_cast<const AstUnario *>(expr)) {
            Tipo tipo = analisarArith(u->operando.get());
            if (tipo == Tipo::INVALIDO) return Tipo::INVALIDO;
            if (tipo != Tipo::INTEGER && tipo != Tipo::FLOAT) {
                adicionar(u->linha, "operacao aritmetica",
                          "Operador aritmetico recebeu tipo nao numerico.");
                return Tipo::INVALIDO;
            }
            return tipo;
        }
        if (const AstBinario *b = dynamic_cast<const AstBinario *>(expr)) {
            Tipo esquerda = analisarArith(b->esquerda.get());
            Tipo direita = analisarArith(b->direita.get());
            if (esquerda == Tipo::INVALIDO || direita == Tipo::INVALIDO)
                return Tipo::INVALIDO;
            if ((esquerda != Tipo::INTEGER && esquerda != Tipo::FLOAT) ||
                (direita != Tipo::INTEGER && direita != Tipo::FLOAT)) {
                adicionar(b->linha, "operacao aritmetica",
                          "Operador aritmetico recebeu tipo nao numerico.");
                return Tipo::INVALIDO;
            }
            if (b->operador == "/") return Tipo::FLOAT;
            if (esquerda == Tipo::FLOAT || direita == Tipo::FLOAT)
                return Tipo::FLOAT;
            return Tipo::INTEGER;
        }
        return Tipo::INVALIDO;
    }

    Tipo analisarRel(const AstRel *expr) {
        if (!expr) return Tipo::INVALIDO;
        if (const AstRelArith *r = dynamic_cast<const AstRelArith *>(expr))
            return analisarArith(r->expressao.get());
        if (const AstComparacao *c = dynamic_cast<const AstComparacao *>(expr)) {
            Tipo esquerda = analisarArith(c->esquerda.get());
            Tipo direita = analisarArith(c->direita.get());
            if (esquerda == Tipo::INVALIDO || direita == Tipo::INVALIDO)
                return Tipo::INVALIDO;
            if ((esquerda != Tipo::INTEGER && esquerda != Tipo::FLOAT) ||
                (direita != Tipo::INTEGER && direita != Tipo::FLOAT)) {
                adicionar(c->linha, "operacao relacional",
                          "Operador relacional recebeu tipo nao numerico.");
                return Tipo::INVALIDO;
            }
            return Tipo::BOOLEANO;
        }
        if (const AstRelBooleana *b = dynamic_cast<const AstRelBooleana *>(expr)) {
            Tipo esquerda = analisarRel(b->esquerda.get());
            Tipo direita = analisarRel(b->direita.get());
            if (esquerda == Tipo::INVALIDO || direita == Tipo::INVALIDO)
                return Tipo::INVALIDO;
            if (esquerda != Tipo::BOOLEANO || direita != Tipo::BOOLEANO) {
                adicionar(b->linha, "operacao booleana",
                          "Os operadores E/OU exigem operandos BOOLEANO.");
                return Tipo::INVALIDO;
            }
            return Tipo::BOOLEANO;
        }
        return Tipo::INVALIDO;
    }

    void analisarComandos(const std::vector<std::unique_ptr<AstComando> > &comandos) {
        for (std::vector<std::unique_ptr<AstComando> >::const_iterator it = comandos.begin();
             it != comandos.end(); ++it) {
            analisarComando(it->get());
        }
    }

    void analisarComando(const AstComando *comando) {
        if (!comando) return;
        if (const AstAtribuicao *a = dynamic_cast<const AstAtribuicao *>(comando)) {
            const Simbolo *destino = tabela.consultar(a->destino);
            if (!destino) {
                adicionar(a->linha, "variavel nao declarada",
                          "Variavel \"" + a->destino + "\" nao foi declarada.", a->destino);
            }
            Tipo origem = analisarArith(a->expressao.get());
            if (!destino || origem == Tipo::INVALIDO) return;
            if (origem == Tipo::FLOAT && destino->tipo == Tipo::INTEGER) {
                adicionar(a->linha, "atribuicao",
                          "Tipos incompativeis na atribuicao.\n"
                          "Esperado: " + nomeTipo(destino->tipo) +
                          ".\nRecebido: " + nomeTipo(origem) + ".", a->destino);
            } else if (origem != Tipo::INTEGER && origem != Tipo::FLOAT) {
                adicionar(a->linha, "atribuicao",
                          "Tipos incompativeis na atribuicao.\n"
                          "Esperado: " + nomeTipo(destino->tipo) +
                          ".\nRecebido: " + nomeTipo(origem) + ".", a->destino);
            }
        } else if (const AstEntrada *e = dynamic_cast<const AstEntrada *>(comando)) {
            if (!tabela.consultar(e->nome))
                adicionar(e->linha, "variavel nao declarada",
                          "Variavel \"" + e->nome + "\" nao foi declarada.", e->nome);
        } else if (const AstSaida *s = dynamic_cast<const AstSaida *>(comando)) {
            if (!s->ehCadeia && !tabela.consultar(s->nome))
                adicionar(s->linha, "variavel nao declarada",
                          "Variavel \"" + s->nome + "\" nao foi declarada.", s->nome);
        } else if (const AstCondicao *c = dynamic_cast<const AstCondicao *>(comando)) {
            Tipo tipo = analisarRel(c->condicao.get());
            if (tipo != Tipo::INVALIDO && tipo != Tipo::BOOLEANO)
                adicionar(c->linha, "condicao",
                          "A condicao do SE deve possuir tipo BOOLEANO.");
            if (c->entao) analisarComandos(c->entao->comandos);
            if (c->senao) analisarComandos(c->senao->comandos);
        } else if (const AstRepeticao *r = dynamic_cast<const AstRepeticao *>(comando)) {
            Tipo tipo = analisarRel(r->condicao.get());
            if (tipo != Tipo::INVALIDO && tipo != Tipo::BOOLEANO)
                adicionar(r->linha, "condicao",
                          "A condicao do ENQTO deve possuir tipo BOOLEANO.");
            if (r->bloco) analisarComandos(r->bloco->comandos);
        } else if (const AstSubAlgoritmo *s =
                       dynamic_cast<const AstSubAlgoritmo *>(comando)) {
            analisarComandos(s->comandos);
        }
    }

public:
    void analisar(const AstPrograma &programa) {
        for (std::vector<std::unique_ptr<AstDeclaracao> >::const_iterator it =
                 programa.declaracoes.begin();
             it != programa.declaracoes.end(); ++it) {
            const AstDeclaracao *d = it->get();
            if (d->tipo != Tipo::INTEGER && d->tipo != Tipo::FLOAT) {
                adicionar(d->linha, "declaracao",
                          "Tipo de declaracao invalido.", d->nome);
                continue;
            }
            if (!tabela.inserir(Simbolo(d->nome, d->tipo, d->linha, "global"))) {
                adicionar(d->linha, "declaracao duplicada",
                          "Variavel \"" + d->nome + "\" ja foi declarada.",
                          d->nome);
            }
        }
        analisarComandos(programa.comandos);
    }

    const std::vector<ErroSemantico> &getErros() const { return erros; }

    void imprimirErros() const {
        for (std::vector<ErroSemantico>::const_iterator it = erros.begin();
             it != erros.end(); ++it) {
            std::cerr << "Erro semantico na linha " << it->linha << ":\n"
                      << it->mensagem;
            if (!it->identificador.empty() &&
                it->mensagem.find("Variavel nao") != std::string::npos) {
                std::cerr << "\nIdentificador: " << it->identificador;
            }
            std::cerr << std::endl;
        }
    }
};

#endif
