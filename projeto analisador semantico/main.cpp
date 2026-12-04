// Integrantes:
// Ian Bacchi Nascimento - RA 258509
// Joao Pedro da Silva Kawano - RA 2453223

#include <iostream>

#include "Lexico.h"
#include "Sintatico.h"
#include "Semantico.h"

using namespace std;

int main(int argc, char *argv[]) {
    if (argc < 2) {
        cerr << "Uso: analisador_semantico <arquivo.gyh>" << endl;
        return 1;
    }

    Lexico lex(argv[1]);
    if (!lex.abriuArquivo()) {
        cerr << "Erro: nao foi possivel abrir o arquivo " << argv[1] << endl;
        return 1;
    }

    Sintatico sintatico(lex);
    int errosSintaticos = sintatico.analisar();
    int errosLexicos = lex.quantidadeErros();
    int errosSemanticos = 0;

    if (errosLexicos == 0 && errosSintaticos == 0) {
        Semantico semantico;
        semantico.analisar(*sintatico.ast());
        errosSemanticos = static_cast<int>(semantico.getErros().size());
        semantico.imprimirErros();
    }

    if (errosLexicos == 0 && errosSintaticos == 0 && errosSemanticos == 0) {
        cout << "Analise concluida: programa semanticamente correto." << endl;
        return 0;
    }

    cout << "Analise concluida com " << errosLexicos << " erro(s) lexico(s), "
         << errosSintaticos << " erro(s) sintatico(s) e "
         << errosSemanticos << " erro(s) semantico(s)." << endl;
    return 1;
}
