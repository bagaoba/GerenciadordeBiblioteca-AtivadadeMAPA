
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>
#include <time.h>

/* Definições de constantes para o sistema de gerenciamento de biblioteca. */
#define MAX_LIVROS 100
#define MAX_USUARIOS 100
#define MAX_EMPRESTIMOS 500
#define DIRETORIO_BACKUPS "backups"
/* Os valores numericos sao gravados no historico de emprestimos. */
#define EMPRESTIMO_ATIVO 1
#define EMPRESTIMO_DEVOLVIDO 0

typedef struct {
    /* A data fica separada em campos para validacao e calculo de prazos. */
    int dia, mes, ano;
} Data;

typedef struct {
    int hora, minuto, segundo;
} Hora;

typedef struct {
    /* Os vetores de texto reservam um caractere para o terminador '\0'. */
    char titulo[101], editora[61], autor[81];
    int codigo, ano_publicacao, total_exemplares, exemplares_disponiveis;
} Livro;

typedef struct {
    int matricula;
    char nome[101], curso[51], telefone[16];
    Data data_cadastro;
    Hora hora_cadastro;
} Usuario;

typedef struct {
    int codigo, matricula_usuario, codigo_livro, status;
    /* O total de renovacoes e reconstruido a partir das datas ao carregar o arquivo. */
    long long renovacoes;
    Data data_emprestimo, data_devolucao_prevista;
} Emprestimo;

/* Vetores em memória; as quantidades indicam quais posições contêm registros. */
Livro livros[MAX_LIVROS];
Usuario usuarios[MAX_USUARIOS];
Emprestimo emprestimos[MAX_EMPRESTIMOS];

int qtd_livros = 0;
int qtd_usuarios = 0;
int qtd_emprestimos = 0;
static char linha_arquivo_pendente[512];
static int tem_linha_arquivo_pendente = 0;

void inicializarLivro(Livro *livro);
void inicializarUsuario(Usuario *usuario);
void inicializarEmprestimo(Emprestimo *emprestimo);
void inicializarSistema();
void exibirMenu();
void executarMenu();
void aguardarEnter();
void cadastrarLivro();
void cadastrarUsuario();
void realizarDevolucao(Emprestimo emprestimos[], int quantidade_emprestimos,
                       Livro livros[], int quantidade_livros);
void pesquisarLivros(Livro livros[], int quantidade_livros);
void pesquisarUsuarios(Usuario usuarios[], int quantidade_usuarios);
void listarEmprestimosAtivos(Emprestimo emprestimos[], int quantidade_emprestimos,
                             Usuario usuarios[], int quantidade_usuarios,
                             Livro livros[], int quantidade_livros);
void relatorioLivrosMaisEmprestados(Emprestimo emprestimos[], int quantidade_emprestimos,
                                    Livro livros[], int quantidade_livros);
void relatorioUsuariosAtrasados(Emprestimo emprestimos[], int quantidade_emprestimos,
                                Usuario usuarios[], int quantidade_usuarios,
                                Livro livros[], int quantidade_livros);
void renovarEmprestimo(Emprestimo emprestimos[], int quantidade_emprestimos);
void menuRelatoriosRenovacoes(Emprestimo emprestimos[], int quantidade_emprestimos,
                              Usuario usuarios[], int quantidade_usuarios,
                              Livro livros[], int quantidade_livros);
int carregarLivros();
int carregarEmprestimos();
int carregarUsuarios();
int persistirEmprestimos(const Emprestimo emprestimos[], int quantidade);
int salvarEmprestimo(const Emprestimo *emprestimo);
int gravarEmprestimo(FILE *arquivo, const Emprestimo *emprestimo);
int salvarLivro(const Livro *livro);
int salvarUsuario(const Usuario *usuario);
void cadastrarEmprestimo();
Usuario *buscarUsuarioPorMatricula(Usuario usuarios[], int quantidade, int matricula);
Livro *buscarLivroPorCodigo(Livro livros[], int quantidade, int codigo);
Emprestimo *buscarEmprestimoPorCodigo(Emprestimo emprestimos[], int quantidade, int codigo);
int codigoEmprestimoExiste(Emprestimo emprestimos[], int quantidade, int codigo);
int textoContemIgnoreCase(const char *texto, const char *consulta);
void exibirLivro(const Livro *livro);
void exibirUsuario(const Usuario *usuario);
void exibirEmprestimoAtivo(const Emprestimo *emprestimo,
                           const Usuario *usuario, const Livro *livro);
int dataValida(Data data);
int adicionarSeteDias(Data *data);
long long diasDesdeInicio(Data data);
int compararDatas(Data primeira, Data segunda);
int obterDataAtual(Data *data);
int obterDataHoraAtual(Data *data, Hora *hora);
int lerData(const char *mensagem, Data *data);
int lerDataArquivo(FILE *arquivo, Data *data, const char *rotulo);
int lerLinhaArquivo(FILE *arquivo, char *texto, size_t tamanho);
int lerLinhaComPendencia(FILE *arquivo, char *texto, size_t tamanho);
int lerCampoArquivo(FILE *arquivo, char *texto, size_t tamanho, const char *rotulo);
int lerDataHoraCadastroArquivo(FILE *arquivo, Usuario *usuario);
int converterInteiro(const char *texto, int *valor);
int codigoLivroExiste(Livro livros[], int quantidade, int codigo);
int matriculaExiste(Usuario usuarios[], int quantidade, int matricula);
int lerTexto(const char *mensagem, char *texto, size_t tamanho);
int lerInteiro(const char *mensagem, int *valor);

int main() {
    inicializarSistema();

    /* Usuários e livros precisam estar carregados antes de validar empréstimos. */
    if (!carregarUsuarios()) {
        return 1;
    }
    if (!carregarLivros()) {
        return 1;
    }
    if (!carregarEmprestimos()) {
        return 1;
    }
    
    printf("Sistema de Biblioteca iniciado!\n");
    printf("Usuarios carregados: %d\n", qtd_usuarios);
    printf("Livros carregados: %d\n", qtd_livros);
    printf("Emprestimos carregados: %d\n", qtd_emprestimos);
    
    executarMenu();

    return 0;
}

void inicializarLivro(Livro *livro) {
    livro->codigo = 0;
    livro->titulo[0] = '\0';
    livro->autor[0] = '\0';
    livro->editora[0] = '\0';
    livro->ano_publicacao = 0;
    livro->total_exemplares = 0;
    livro->exemplares_disponiveis = 0;
}

void inicializarUsuario(Usuario *usuario) {
    usuario->matricula = 0;
    usuario->nome[0] = '\0';
    usuario->curso[0] = '\0';
    usuario->telefone[0] = '\0';

    usuario->data_cadastro.dia = 0;
    usuario->data_cadastro.mes = 0;
    usuario->data_cadastro.ano = 0;
    usuario->hora_cadastro.hora = 0;
    usuario->hora_cadastro.minuto = 0;
    usuario->hora_cadastro.segundo = 0;
}

void inicializarEmprestimo(Emprestimo *emprestimo) {
    emprestimo->codigo = 0;
    emprestimo->matricula_usuario = 0;
    emprestimo->codigo_livro = 0;

    emprestimo->data_emprestimo.dia = 0;
    emprestimo->data_emprestimo.mes = 0;
    emprestimo->data_emprestimo.ano = 0;

    emprestimo->data_devolucao_prevista.dia = 0;
    emprestimo->data_devolucao_prevista.mes = 0;
    emprestimo->data_devolucao_prevista.ano = 0;

    emprestimo->status = 0;
    emprestimo->renovacoes = 0;
}

void inicializarSistema() {
    int i;

    for (i = 0; i < MAX_LIVROS; i++) {
        inicializarLivro(&livros[i]);
    }

    for (i = 0; i < MAX_USUARIOS; i++) {
        inicializarUsuario(&usuarios[i]);
    }

    for (i = 0; i < MAX_EMPRESTIMOS; i++) {
        inicializarEmprestimo(&emprestimos[i]);
    }

    qtd_livros = 0;
    qtd_usuarios = 0;
    qtd_emprestimos = 0;
    linha_arquivo_pendente[0] = '\0';
    tem_linha_arquivo_pendente = 0;

}

void exibirMenu() {
    printf("\n===== SISTEMA DE BIBLIOTECA =====\n");
    printf("1 - Cadastrar livros\n");
    printf("2 - Cadastrar usuarios\n");
    printf("3 - Emprestimos\n");
    printf("4 - Devolucoes\n");
    printf("5 - Relatorios\n");
    printf("6 - Pesquisar livros\n");
    printf("7 - Pesquisar usuarios\n");
    printf("8 - Listar emprestimos ativos\n");
    printf("0 - Sair\n");
    printf("Escolha uma opcao: ");
}

int lerTexto(const char *mensagem, char *texto, size_t tamanho) {
    size_t comprimento;
    int caractere;

    if (tamanho < 2) {
        return 0;
    }

    for (;;) {
        printf("%s", mensagem);

        if (fgets(texto, (int)tamanho, stdin) == NULL) {
            return 0;
        }

        comprimento = strcspn(texto, "\n");
        if (texto[comprimento] == '\n') {
            texto[comprimento] = '\0';
            return 1;
        }

        /* Sem '\n', verifica se o campo acabou no limite ou se foi truncado. */
        caractere = getchar();
        if (caractere == '\n' || caractere == EOF) {
            return 1;
        }

        while (caractere != '\n' && caractere != EOF) {
            caractere = getchar();
        }

        printf("Texto muito longo. Tente novamente.\n");
    }
}

int lerInteiro(const char *mensagem, int *valor) {
    char entrada[128];

    for (;;) {
        if (!lerTexto(mensagem, entrada, sizeof(entrada))) {
            return 0;
        }

        if (!converterInteiro(entrada, valor)) {
            printf("Entrada invalida. Digite um numero inteiro.\n");
            continue;
        }

        return 1;
    }
}

int converterInteiro(const char *texto, int *valor) {
    char *fim;
    long numero;

    errno = 0;
    numero = strtol(texto, &fim, 10);

    if (fim != texto) {
        while (isspace((unsigned char)*fim)) {
            fim++;
        }
    }

    if (fim == texto || *fim != '\0' || errno == ERANGE ||
        numero < INT_MIN || numero > INT_MAX) {
        return 0;
    }

    *valor = (int)numero;
    return 1;
}

int lerLinhaArquivo(FILE *arquivo, char *texto, size_t tamanho) {
    size_t comprimento;
    int caractere;

    if (tamanho < 2) {
        return -1;
    }

    if (fgets(texto, (int)tamanho, arquivo) == NULL) {
        return 0;
    }

    comprimento = strcspn(texto, "\n");
    if (texto[comprimento] == '\n') {
        texto[comprimento] = '\0';
        if (comprimento > 0 && texto[comprimento - 1] == '\r') {
            texto[comprimento - 1] = '\0';
        }
        return 1;
    }

    caractere = fgetc(arquivo);
    if (caractere == '\n' || caractere == EOF) {
        if (comprimento > 0 && texto[comprimento - 1] == '\r') {
            texto[comprimento - 1] = '\0';
        }
        return 1;
    }

    while (caractere != '\n' && caractere != EOF) {
        caractere = fgetc(arquivo);
    }

    return -1;
}

int lerLinhaComPendencia(FILE *arquivo, char *texto, size_t tamanho) {
    size_t comprimento;

    if (!tem_linha_arquivo_pendente) {
        return lerLinhaArquivo(arquivo, texto, tamanho);
    }

    comprimento = strlen(linha_arquivo_pendente);
    if (comprimento >= tamanho) {
        return -1;
    }

    memcpy(texto, linha_arquivo_pendente, comprimento + 1);
    linha_arquivo_pendente[0] = '\0';
    tem_linha_arquivo_pendente = 0;
    return 1;
}

int lerCampoArquivo(FILE *arquivo, char *texto, size_t tamanho, const char *rotulo) {
    char linha[512];
    char *conteudo;
    const char *rotulo_sem_espacos = rotulo;
    size_t tamanho_rotulo;
    size_t comprimento;
    int resultado;

    /* Os arquivos aceitam linhas vazias e os separadores "||" dos registros. */
    do {
        resultado = lerLinhaComPendencia(arquivo, linha, sizeof(linha));
        if (resultado != 1) {
            return resultado;
        }

        conteudo = linha;
        while (isspace((unsigned char)*conteudo)) {
            conteudo++;
        }
    } while (*conteudo == '\0');

    while (isspace((unsigned char)*rotulo_sem_espacos)) {
        rotulo_sem_espacos++;
    }

    if (conteudo[0] == '|' && conteudo[1] == '|') {
        conteudo += 2;
        while (isspace((unsigned char)*conteudo)) {
            conteudo++;
        }
    }

    tamanho_rotulo = strlen(rotulo_sem_espacos);
    if (strncmp(conteudo, rotulo_sem_espacos, tamanho_rotulo) == 0) {
        conteudo += tamanho_rotulo;
    }

    comprimento = strlen(conteudo);
    if (comprimento >= tamanho) {
        return -1;
    }

    memcpy(texto, conteudo, comprimento + 1);
    return 1;
}

int lerDataHoraCadastroArquivo(FILE *arquivo, Usuario *usuario) {
    const char rotulo[] = "Data e hora do cadastro: ";
    char linha[512];
    char *conteudo;
    char caractere_extra;
    int resultado;
    int campos_lidos;
    Data data;
    Hora hora;

    for (;;) {
        resultado = lerLinhaComPendencia(arquivo, linha, sizeof(linha));
        if (resultado == 0) {
            return 0;
        }
        if (resultado < 0) {
            return -1;
        }

        conteudo = linha;
        while (isspace((unsigned char)*conteudo)) {
            conteudo++;
        }
        if (conteudo[0] == '|' && conteudo[1] == '|') {
            conteudo += 2;
            while (isspace((unsigned char)*conteudo)) {
                conteudo++;
            }
        }
        if (*conteudo == '\0') {
            continue;
        }

        /* Missing metadata means this is the next user record, not a malformed one. */
        if (strncmp(conteudo, rotulo, sizeof(rotulo) - 1) != 0) {
            memcpy(linha_arquivo_pendente, linha, strlen(linha) + 1);
            tem_linha_arquivo_pendente = 1;
            return 0;
        }

        campos_lidos = sscanf(conteudo + sizeof(rotulo) - 1,
                              "%d/%d/%d %d:%d:%d %c",
                              &data.dia, &data.mes, &data.ano,
                              &hora.hora, &hora.minuto, &hora.segundo,
                              &caractere_extra);
        if (campos_lidos != 6 || !dataValida(data) ||
            hora.hora < 0 || hora.hora > 23 ||
            hora.minuto < 0 || hora.minuto > 59 ||
            hora.segundo < 0 || hora.segundo > 59) {
            return -1;
        }

        usuario->data_cadastro = data;
        usuario->hora_cadastro = hora;
        return 1;
    }
}

int carregarUsuarios() {
    FILE *arquivo;
    Usuario usuario;
    char linha_matricula[128];
    int resultado;
    int matricula;

    arquivo = fopen("usuarios.txt", "r");
    if (arquivo == NULL) {
        if (errno == ENOENT) {
            return 1;
        }

        perror("Nao foi possivel abrir usuarios.txt");
        return 0;
    }

    for (;;) {
        resultado = lerCampoArquivo(arquivo, linha_matricula, sizeof(linha_matricula), " Matricula: ");
        if (resultado == 0) {
            break;
        }
        if (resultado < 0 || !converterInteiro(linha_matricula, &matricula)) {
            fprintf(stderr, "Erro: registro invalido em usuarios.txt.\n");
            fclose(arquivo);
            return 0;
        }

        inicializarUsuario(&usuario);
        usuario.matricula = matricula;
        if (lerCampoArquivo(arquivo, usuario.nome, sizeof(usuario.nome), "Nome: ") != 1 ||
            lerCampoArquivo(arquivo, usuario.curso, sizeof(usuario.curso), "Curso: ") != 1 ||
            lerCampoArquivo(arquivo, usuario.telefone, sizeof(usuario.telefone), "Telefone/WhatsApp: ") != 1) {
            fprintf(stderr, "Erro: registro incompleto ou campo muito longo em usuarios.txt.\n");
            fclose(arquivo);
            return 0;
        }

        resultado = lerDataHoraCadastroArquivo(arquivo, &usuario);
        if (resultado < 0) {
            fprintf(stderr, "Erro: data ou hora de cadastro invalida em usuarios.txt.\n");
            fclose(arquivo);
            return 0;
        }

        if (qtd_usuarios >= MAX_USUARIOS) {
            fprintf(stderr, "Erro: usuarios.txt excede o limite de %d usuarios.\n", MAX_USUARIOS);
            fclose(arquivo);
            return 0;
        }

        if (matriculaExiste(usuarios, qtd_usuarios, usuario.matricula)) {
            fprintf(stderr, "Erro: matricula duplicada em usuarios.txt.\n");
            fclose(arquivo);
            return 0;
        }

        usuarios[qtd_usuarios] = usuario;
        qtd_usuarios++;
    }

    if (ferror(arquivo)) {
        perror("Erro ao ler usuarios.txt");
        fclose(arquivo);
        return 0;
    }

    if (fclose(arquivo) != 0) {
        perror("Erro ao fechar usuarios.txt");
        return 0;
    }

    return 1;
}

int carregarLivros() {
    FILE *arquivo;
    Livro livro;
    char linha_inteiro[128];
    int resultado;
    int valor;

    arquivo = fopen("livros.txt", "r");
    if (arquivo == NULL) {
        if (errno == ENOENT) {
            return 1;
        }

        perror("Nao foi possivel abrir livros.txt");
        return 0;
    }

    for (;;) {
        resultado = lerCampoArquivo(arquivo, linha_inteiro, sizeof(linha_inteiro), "Codigo: ");
        if (resultado == 0) {
            break;
        }
        if (resultado < 0 || !converterInteiro(linha_inteiro, &valor)) {
            fprintf(stderr, "Erro: registro invalido em livros.txt.\n");
            fclose(arquivo);
            return 0;
        }

        inicializarLivro(&livro);
        livro.codigo = valor;
        if (lerCampoArquivo(arquivo, livro.titulo, sizeof(livro.titulo), "Titulo: ") != 1 ||
            lerCampoArquivo(arquivo, livro.autor, sizeof(livro.autor), "Autor: ") != 1 ||
            lerCampoArquivo(arquivo, livro.editora, sizeof(livro.editora), "Editora: ") != 1 ||
            lerCampoArquivo(arquivo, linha_inteiro, sizeof(linha_inteiro),
                            "Ano de publicacao: ") != 1 ||
            !converterInteiro(linha_inteiro, &livro.ano_publicacao) ||
            lerCampoArquivo(arquivo, linha_inteiro, sizeof(linha_inteiro),
                            "Total de exemplares: ") != 1 ||
            !converterInteiro(linha_inteiro, &livro.total_exemplares) ||
            lerCampoArquivo(arquivo, linha_inteiro, sizeof(linha_inteiro),
                            "Exemplares disponiveis: ") != 1 ||
            !converterInteiro(linha_inteiro, &livro.exemplares_disponiveis)) {
            fprintf(stderr, "Erro: registro incompleto ou invalido em livros.txt.\n");
            fclose(arquivo);
            return 0;
        }

        if (qtd_livros >= MAX_LIVROS) {
            fprintf(stderr, "Erro: livros.txt excede o limite de %d livros.\n",
                    MAX_LIVROS);
            fclose(arquivo);
            return 0;
        }

        if (codigoLivroExiste(livros, qtd_livros, livro.codigo)) {
            fprintf(stderr, "Erro: codigo duplicado em livros.txt.\n");
            fclose(arquivo);
            return 0;
        }

        livros[qtd_livros] = livro;
        qtd_livros++;
    }

    if (ferror(arquivo)) {
        perror("Erro ao ler livros.txt");
        fclose(arquivo);
        return 0;
    }

    if (fclose(arquivo) != 0) {
        perror("Erro ao fechar livros.txt");
        return 0;
    }

    return 1;
}

int carregarEmprestimos() {
    FILE *arquivo;
    Emprestimo emprestimo;
    char linha[128];
    int resultado;
    int codigo;
    Livro *livro;
    long long dias_prazo;

    arquivo = fopen("emprestimos.txt", "r");
    if (arquivo == NULL) {
        if (errno == ENOENT) {
            return 1;
        }

        perror("Nao foi possivel abrir emprestimos.txt");
        return 0;
    }

    for (;;) {
        inicializarEmprestimo(&emprestimo);
        resultado = lerCampoArquivo(arquivo, linha, sizeof(linha),
                                    "Codigo do emprestimo: ");
        if (resultado == 0) {
            break;
        }
        if (resultado < 0 || !converterInteiro(linha, &emprestimo.codigo)) {
            fprintf(stderr, "Erro: registro invalido em emprestimos.txt.\n");
            fclose(arquivo);
            return 0;
        }
        codigo = emprestimo.codigo;

        if (lerCampoArquivo(arquivo, linha, sizeof(linha),
                            "Matricula do usuario: ") != 1 ||
            !converterInteiro(linha, &emprestimo.matricula_usuario) ||
            lerCampoArquivo(arquivo, linha, sizeof(linha),
                            "Codigo do livro: ") != 1 ||
            !converterInteiro(linha, &emprestimo.codigo_livro) ||
            !lerDataArquivo(arquivo, &emprestimo.data_emprestimo,
                            "Data do emprestimo") ||
            !lerDataArquivo(arquivo, &emprestimo.data_devolucao_prevista,
                            "Data prevista de devolucao") ||
            lerCampoArquivo(arquivo, linha, sizeof(linha), "Status: ") != 1) {
            fprintf(stderr, "Erro: registro incompleto ou invalido em emprestimos.txt.\n");
            fclose(arquivo);
            return 0;
        }

        if (strcmp(linha, "EMPRESTIMO_ATIVO") == 0) {
            emprestimo.status = EMPRESTIMO_ATIVO;
        } else if (strcmp(linha, "EMPRESTIMO_DEVOLVIDO") == 0) {
            emprestimo.status = EMPRESTIMO_DEVOLVIDO;
        } else {
            fprintf(stderr, "Erro: status invalido em emprestimos.txt.\n");
            fclose(arquivo);
            return 0;
        }

        if (qtd_emprestimos >= MAX_EMPRESTIMOS) {
            fprintf(stderr, "Erro: emprestimos.txt excede o limite de %d emprestimos.\n",
                    MAX_EMPRESTIMOS);
            fclose(arquivo);
            return 0;
        }

        if (!dataValida(emprestimo.data_emprestimo) ||
            !dataValida(emprestimo.data_devolucao_prevista)) {
            fprintf(stderr, "Erro: data invalida em emprestimos.txt.\n");
            fclose(arquivo);
            return 0;
        }

        dias_prazo = diasDesdeInicio(emprestimo.data_devolucao_prevista) -
                     diasDesdeInicio(emprestimo.data_emprestimo);
        /* Cada renovacao acrescenta sete dias ao prazo original do emprestimo. */
        if (dias_prazo < 7 || dias_prazo % 7 != 0) {
            fprintf(stderr, "Erro: prazo de devolucao invalido em emprestimos.txt.\n");
            fclose(arquivo);
            return 0;
        }
        emprestimo.renovacoes = dias_prazo / 7 - 1;

        if (codigoEmprestimoExiste(emprestimos, qtd_emprestimos, codigo)) {
            fprintf(stderr, "Erro: codigo de emprestimo duplicado em emprestimos.txt.\n");
            fclose(arquivo);
            return 0;
        }

        if (buscarUsuarioPorMatricula(usuarios, qtd_usuarios,
                                      emprestimo.matricula_usuario) == NULL) {
            fprintf(stderr, "Erro: usuario inexistente em emprestimos.txt.\n");
            fclose(arquivo);
            return 0;
        }

        livro = buscarLivroPorCodigo(livros, qtd_livros, emprestimo.codigo_livro);
        if (livro == NULL) {
            fprintf(stderr, "Erro: livro inexistente em emprestimos.txt.\n");
            fclose(arquivo);
            return 0;
        }

        if (emprestimo.status == EMPRESTIMO_ATIVO) {
            if (livro->exemplares_disponiveis <= 0) {
                fprintf(stderr, "Erro: emprestimos ativos excedem exemplares disponiveis.\n");
                fclose(arquivo);
                return 0;
            }
            /* O arquivo guarda o estoque inicial; emprestimos ativos reduzem o saldo em memoria. */
            livro->exemplares_disponiveis--;
        }

        emprestimo.codigo = codigo;
        emprestimos[qtd_emprestimos] = emprestimo;
        qtd_emprestimos++;
    }

    if (ferror(arquivo)) {
        perror("Erro ao ler emprestimos.txt");
        fclose(arquivo);
        return 0;
    }

    if (fclose(arquivo) != 0) {
        perror("Erro ao fechar emprestimos.txt");
        return 0;
    }

    return 1;
}

int codigoLivroExiste(Livro livros[], int quantidade, int codigo) {
    int i;

    for (i = 0; i < quantidade; i++) {
        if (livros[i].codigo == codigo) {
            return 1;
        }
    }

    return 0;
}

int codigoEmprestimoExiste(Emprestimo emprestimos[], int quantidade, int codigo) {
    int i;

    for (i = 0; i < quantidade; i++) {
        if (emprestimos[i].codigo == codigo) {
            return 1;
        }
    }

    return 0;
}

Usuario *buscarUsuarioPorMatricula(Usuario usuarios[], int quantidade, int matricula) {
    int i;

    for (i = 0; i < quantidade; i++) {
        if (usuarios[i].matricula == matricula) {
            return &usuarios[i];
        }
    }

    return NULL;
}

Livro *buscarLivroPorCodigo(Livro livros[], int quantidade, int codigo) {
    int i;

    for (i = 0; i < quantidade; i++) {
        if (livros[i].codigo == codigo) {
            return &livros[i];
        }
    }

    return NULL;
}

Emprestimo *buscarEmprestimoPorCodigo(Emprestimo emprestimos[], int quantidade, int codigo) {
    int i;

    for (i = 0; i < quantidade; i++) {
        if (emprestimos[i].codigo == codigo) {
            return &emprestimos[i];
        }
    }

    return NULL;
}

int textoContemIgnoreCase(const char *texto, const char *consulta) {
    const char *inicio;
    const char *parte_texto;
    const char *parte_consulta;

    if (*consulta == '\0') {
        return 1;
    }

    for (inicio = texto; *inicio != '\0'; inicio++) {
        parte_texto = inicio;
        parte_consulta = consulta;
        while (*parte_consulta != '\0' && *parte_texto != '\0' &&
               tolower((unsigned char)*parte_texto) ==
                   tolower((unsigned char)*parte_consulta)) {
            parte_texto++;
            parte_consulta++;
        }
        if (*parte_consulta == '\0') {
            return 1;
        }
    }

    return 0;
}

void exibirLivro(const Livro *livro) {
    printf("Codigo: %d | Titulo: %s | Autor: %s | Editora: %s\n",
           livro->codigo, livro->titulo, livro->autor, livro->editora);
    printf("Ano: %d | Exemplares: %d disponiveis de %d\n",
           livro->ano_publicacao, livro->exemplares_disponiveis,
           livro->total_exemplares);
}

void exibirUsuario(const Usuario *usuario) {
    printf("Matricula: %d | Nome: %s | Curso: %s | Telefone: %s\n",
           usuario->matricula, usuario->nome, usuario->curso, usuario->telefone);
    if (usuario->data_cadastro.ano > 0) {
        printf("Cadastrado em: %02d/%02d/%04d %02d:%02d:%02d\n",
               usuario->data_cadastro.dia,
               usuario->data_cadastro.mes,
               usuario->data_cadastro.ano,
               usuario->hora_cadastro.hora,
               usuario->hora_cadastro.minuto,
               usuario->hora_cadastro.segundo);
    }
}

void exibirEmprestimoAtivo(const Emprestimo *emprestimo,
                           const Usuario *usuario, const Livro *livro) {
    printf("Emprestimo %d | Usuario: %d (%s) | Livro: %d (%s)\n",
           emprestimo->codigo,
           emprestimo->matricula_usuario,
           usuario != NULL ? usuario->nome : "nao encontrado",
           emprestimo->codigo_livro,
           livro != NULL ? livro->titulo : "nao encontrado");
    printf("Data: %02d/%02d/%04d | Devolucao prevista: %02d/%02d/%04d"
           " | Renovacoes: %lld | Status: EMPRESTIMO_ATIVO\n",
           emprestimo->data_emprestimo.dia,
           emprestimo->data_emprestimo.mes,
           emprestimo->data_emprestimo.ano,
           emprestimo->data_devolucao_prevista.dia,
           emprestimo->data_devolucao_prevista.mes,
           emprestimo->data_devolucao_prevista.ano,
           emprestimo->renovacoes);
}

int dataValida(Data data) {
    int dias_no_mes;

    if (data.ano < 1 || data.mes < 1 || data.mes > 12) {
        return 0;
    }

    switch (data.mes) {
        case 2:
            dias_no_mes = (data.ano % 4 == 0 &&
                           (data.ano % 100 != 0 || data.ano % 400 == 0)) ? 29 : 28;
            break;
        case 4:
        case 6:
        case 9:
        case 11:
            dias_no_mes = 30;
            break;
        default:
            dias_no_mes = 31;
    }

    return data.dia >= 1 && data.dia <= dias_no_mes;
}

int adicionarSeteDias(Data *data) {
    int i;

    for (i = 0; i < 7; i++) {
        data->dia++;
        if (!dataValida(*data)) {
            if (data->mes == 12 && data->ano == INT_MAX) {
                return 0;
            }
            data->dia = 1;
            data->mes++;
            if (data->mes > 12) {
                data->mes = 1;
                data->ano++;
            }
        }
    }

    return 1;
}

long long diasDesdeInicio(Data data) {
    long long anos_completos;
    long long dias;
    int mes;

    /* Converte a data gregoriana em dias para comparar sem depender de fuso horario. */
    anos_completos = (long long)data.ano - 1;
    dias = anos_completos * 365 + anos_completos / 4 -
           anos_completos / 100 + anos_completos / 400;

    for (mes = 1; mes < data.mes; mes++) {
        if (mes == 2) {
            dias += (data.ano % 4 == 0 &&
                     (data.ano % 100 != 0 || data.ano % 400 == 0)) ? 29 : 28;
        } else if (mes == 4 || mes == 6 || mes == 9 || mes == 11) {
            dias += 30;
        } else {
            dias += 31;
        }
    }

    return dias + data.dia - 1;
}

int compararDatas(Data primeira, Data segunda) {
    long long dias_primeira;
    long long dias_segunda;

    dias_primeira = diasDesdeInicio(primeira);
    dias_segunda = diasDesdeInicio(segunda);
    if (dias_primeira < dias_segunda) {
        return -1;
    }
    if (dias_primeira > dias_segunda) {
        return 1;
    }
    return 0;
}

int obterDataAtual(Data *data) {
    Hora hora;

    return obterDataHoraAtual(data, &hora);
}

int obterDataHoraAtual(Data *data, Hora *hora) {
    time_t agora;
    struct tm *data_local;

    agora = time(NULL);
    if (agora == (time_t)-1) {
        fprintf(stderr, "Erro: nao foi possivel obter a data atual do sistema.\n");
        return 0;
    }

    data_local = localtime(&agora);
    if (data_local == NULL) {
        fprintf(stderr, "Erro: nao foi possivel converter a data atual do sistema.\n");
        return 0;
    }

    data->dia = data_local->tm_mday;
    data->mes = data_local->tm_mon + 1;
    data->ano = data_local->tm_year + 1900;
    hora->hora = data_local->tm_hour;
    hora->minuto = data_local->tm_min;
    hora->segundo = data_local->tm_sec;
    return 1;
}

int lerData(const char *mensagem, Data *data) {
    for (;;) {
        printf("%s\n", mensagem);
        if (!lerInteiro("  Dia: ", &data->dia) ||
            !lerInteiro("  Mes: ", &data->mes) ||
            !lerInteiro("  Ano: ", &data->ano)) {
            return 0;
        }

        if (dataValida(*data)) {
            return 1;
        }

        printf("Data invalida. Informe dia, mes e ano novamente.\n");
    }
}

int lerDataArquivo(FILE *arquivo, Data *data, const char *rotulo) {
    char linha[128];
    char mensagem[80];

    snprintf(mensagem, sizeof(mensagem), "%s - dia: ", rotulo);
    if (lerCampoArquivo(arquivo, linha, sizeof(linha), mensagem) != 1 ||
        !converterInteiro(linha, &data->dia)) {
        return 0;
    }

    snprintf(mensagem, sizeof(mensagem), "%s - mes: ", rotulo);
    if (lerCampoArquivo(arquivo, linha, sizeof(linha), mensagem) != 1 ||
        !converterInteiro(linha, &data->mes)) {
        return 0;
    }

    snprintf(mensagem, sizeof(mensagem), "%s - ano: ", rotulo);
    if (lerCampoArquivo(arquivo, linha, sizeof(linha), mensagem) != 1 ||
        !converterInteiro(linha, &data->ano)) {
        return 0;
    }

    return 1;
}

int matriculaExiste(Usuario usuarios[], int quantidade, int matricula) {
    int i;

    for (i = 0; i < quantidade; i++) {
        if (usuarios[i].matricula == matricula) {
            return 1;
        }
    }

    return 0;
}

int criarBackupArquivo(const char *nome_arquivo) {
    FILE *origem;
    FILE *destino;
    char nome_backup[512];
    char nome_temporario[520];
    unsigned char buffer[4096];
    size_t bytes_lidos;
    int erro = 0;

    if (snprintf(nome_backup, sizeof(nome_backup), "%s/%s.bak",
                 DIRETORIO_BACKUPS, nome_arquivo) >=
            (int)sizeof(nome_backup) ||
        snprintf(nome_temporario, sizeof(nome_temporario), "%s.tmp",
                 nome_backup) >= (int)sizeof(nome_temporario)) {
        fprintf(stderr, "Erro: caminho de backup muito longo.\n");
        return 0;
    }

    /* O .bak guarda a versao anterior; a copia temporaria evita publicar uma copia parcial. */
    origem = fopen(nome_arquivo, "rb");
    if (origem == NULL) {
        if (errno == ENOENT) {
            return 1;
        }

        perror("Nao foi possivel abrir dados para backup");
        return 0;
    }

    destino = fopen(nome_temporario, "wb");
    if (destino == NULL) {
        perror("Nao foi possivel criar arquivo temporario de backup");
        fclose(origem);
        return 0;
    }

    while ((bytes_lidos = fread(buffer, 1, sizeof(buffer), origem)) > 0) {
        if (fwrite(buffer, 1, bytes_lidos, destino) != bytes_lidos) {
            erro = 1;
            break;
        }
    }
    if (ferror(origem)) {
        erro = 1;
    }

    if (fclose(origem) != 0) {
        erro = 1;
    }
    if (fclose(destino) != 0) {
        erro = 1;
    }

    if (erro) {
        perror("Erro ao copiar dados para o backup");
        remove(nome_temporario);
        return 0;
    }

    if (remove(nome_backup) != 0 && errno != ENOENT) {
        perror("Nao foi possivel substituir o backup anterior");
        remove(nome_temporario);
        return 0;
    }
    if (rename(nome_temporario, nome_backup) != 0) {
        perror("Nao foi possivel concluir o backup");
        remove(nome_temporario);
        return 0;
    }

    return 1;
}

int salvarLivro(const Livro *livro) {
    FILE *arquivo;

    if (!criarBackupArquivo("livros.txt")) {
        return 0;
    }

    arquivo = fopen("livros.txt", "a"); // Abre o arquivo "livros.txt" e adiciona o conteúdo no final preservando o conteúdo existente
    if (arquivo == NULL) {
        perror("Nao foi possivel abrir livros.txt para gravacao");
        return 0;
    }

    if (fprintf(arquivo,
                "\n|| Codigo: %d\n|| Titulo: %s\n|| Autor: %s\n|| Editora: %s\n"
                "|| Ano de publicacao: %d\n|| Total de exemplares: %d\n"
                "|| Exemplares disponiveis: %d\n",
                livro->codigo,
                livro->titulo,
                livro->autor,
                livro->editora,
                livro->ano_publicacao,
                livro->total_exemplares,
                livro->exemplares_disponiveis) < 0) {
        perror("Erro ao gravar livros.txt");
        fclose(arquivo);
        return 0;
    }

    if (fclose(arquivo) != 0) {
        perror("Erro ao fechar livros.txt");
        return 0;
    }

    return 1;
}

int salvarEmprestimo(const Emprestimo *emprestimo) {
    FILE *arquivo;

    if (!criarBackupArquivo("emprestimos.txt")) {
        return 0;
    }

    arquivo = fopen("emprestimos.txt", "a");
    if (arquivo == NULL) {
        perror("Nao foi possivel abrir emprestimos.txt para gravacao");
        return 0;
    }

    if (!gravarEmprestimo(arquivo, emprestimo)) {
        perror("Erro ao gravar emprestimos.txt");
        fclose(arquivo);
        return 0;
    }

    if (fclose(arquivo) != 0) {
        perror("Erro ao fechar emprestimos.txt");
        return 0;
    }

    return 1;
}

int gravarEmprestimo(FILE *arquivo, const Emprestimo *emprestimo) {
    const char *status;

    status = emprestimo->status == EMPRESTIMO_ATIVO
                 ? "EMPRESTIMO_ATIVO"
                 : "EMPRESTIMO_DEVOLVIDO";

    return fprintf(arquivo,
                   "|| Codigo do emprestimo: %d\n"
                   "|| Matricula do usuario: %d\n"
                   "|| Codigo do livro: %d\n"
                   "|| Data do emprestimo - dia: %d\n"
                   "|| Data do emprestimo - mes: %d\n"
                   "|| Data do emprestimo - ano: %d\n"
                   "|| Data prevista de devolucao - dia: %d\n"
                   "|| Data prevista de devolucao - mes: %d\n"
                   "|| Data prevista de devolucao - ano: %d\n"
                   "|| Status: %s\n",
                   emprestimo->codigo,
                   emprestimo->matricula_usuario,
                   emprestimo->codigo_livro,
                   emprestimo->data_emprestimo.dia,
                   emprestimo->data_emprestimo.mes,
                   emprestimo->data_emprestimo.ano,
                   emprestimo->data_devolucao_prevista.dia,
                   emprestimo->data_devolucao_prevista.mes,
                   emprestimo->data_devolucao_prevista.ano,
                   status) >= 0;
}

int persistirEmprestimos(const Emprestimo emprestimos[], int quantidade) {
    FILE *arquivo;
    int i;
    int arquivo_original_movido = 0;

    /* Grava o histórico novo à parte para poder restaurar o original se a troca falhar. */
    arquivo = fopen("emprestimos.tmp", "w");
    if (arquivo == NULL) {
        perror("Nao foi possivel criar emprestimos.tmp");
        return 0;
    }

    for (i = 0; i < quantidade; i++) {
        if (!gravarEmprestimo(arquivo, &emprestimos[i])) {
            perror("Erro ao gravar emprestimos.tmp");
            fclose(arquivo);
            remove("emprestimos.tmp");
            return 0;
        }
    }

    if (fclose(arquivo) != 0) {
        perror("Erro ao fechar emprestimos.tmp");
        remove("emprestimos.tmp");
        return 0;
    }

    if (remove(DIRETORIO_BACKUPS "/emprestimos.txt.bak") != 0 && errno != ENOENT) {
        perror("Nao foi possivel remover backup de emprestimos.txt");
        remove("emprestimos.tmp");
        return 0;
    }

    if (rename("emprestimos.txt",
               DIRETORIO_BACKUPS "/emprestimos.txt.bak") == 0) {
        arquivo_original_movido = 1;
    } else if (errno != ENOENT) {
        perror("Nao foi possivel preservar emprestimos.txt");
        remove("emprestimos.tmp");
        return 0;
    }

    if (rename("emprestimos.tmp", "emprestimos.txt") != 0) {
        perror("Nao foi possivel substituir emprestimos.txt");
        if (arquivo_original_movido &&
            rename(DIRETORIO_BACKUPS "/emprestimos.txt.bak",
                   "emprestimos.txt") != 0) {
            perror("Falha ao restaurar emprestimos.txt");
        }
        remove("emprestimos.tmp");
        return 0;
    }

    /* O .bak e mantido apos o sucesso como backup da versao anterior. */
    return 1;
}

int salvarUsuario(const Usuario *usuario) {
    FILE *arquivo;

    if (!criarBackupArquivo("usuarios.txt")) {
        return 0;
    }

    arquivo = fopen("usuarios.txt", "a");
    if (arquivo == NULL) {
        perror("Nao foi possivel abrir usuarios.txt para gravacao");
        return 0;
    }

    if (fprintf(arquivo,
                "\n|| Matricula: %d\n|| Nome: %s\n|| Curso: %s\n"
                "|| Telefone/WhatsApp: %s\n"
                "|| Data e hora do cadastro: %02d/%02d/%04d %02d:%02d:%02d\n",
                usuario->matricula,
                usuario->nome,
                usuario->curso,
                usuario->telefone,
                usuario->data_cadastro.dia,
                usuario->data_cadastro.mes,
                usuario->data_cadastro.ano,
                usuario->hora_cadastro.hora,
                usuario->hora_cadastro.minuto,
                usuario->hora_cadastro.segundo) < 0) {
        perror("Erro ao gravar usuarios.txt");
        fclose(arquivo);
        return 0;
    }

    if (fclose(arquivo) != 0) {
        perror("Erro ao fechar usuarios.txt");
        return 0;
    }

    return 1;
}

void cadastrarUsuario() {
    Usuario novo_usuario;
    int duplicado;

    if (qtd_usuarios >= MAX_USUARIOS) {
        printf("Limite de usuarios atingido!\n");
        return;
    }

    inicializarUsuario(&novo_usuario);

    printf("\n===== CADASTRO DE USUARIO =====\n");

    do {
        if (!lerInteiro("Matricula: ", &novo_usuario.matricula)) {
            printf("\nCadastro cancelado: entrada encerrada.\n");
            return;
        }

        duplicado = matriculaExiste(usuarios, qtd_usuarios, novo_usuario.matricula);

        if (duplicado) {
            printf("Ja existe um usuario com essa matricula. Digite outra.\n");
        }
    } while (duplicado);

    if (!lerTexto("Nome: ", novo_usuario.nome, sizeof(novo_usuario.nome)) ||
        !lerTexto("Curso: ", novo_usuario.curso, sizeof(novo_usuario.curso)) ||
        !lerTexto("Telefone: ", novo_usuario.telefone, sizeof(novo_usuario.telefone))) {
        printf("\nCadastro cancelado: entrada encerrada.\n");
        return;
    }

    if (!obterDataHoraAtual(&novo_usuario.data_cadastro,
                            &novo_usuario.hora_cadastro)) {
        printf("Usuario nao cadastrado porque nao foi possivel obter a data e hora.\n");
        return;
    }

    if (!salvarUsuario(&novo_usuario)) {
        printf("Usuario nao cadastrado porque nao foi possivel salvar os dados.\n");
        return;
    }

    usuarios[qtd_usuarios] = novo_usuario;
    qtd_usuarios++;

    printf("\nUsuario cadastrado com sucesso!\n");
    printf("Data e hora do cadastro: %02d/%02d/%04d %02d:%02d:%02d\n",
           novo_usuario.data_cadastro.dia,
           novo_usuario.data_cadastro.mes,
           novo_usuario.data_cadastro.ano,
           novo_usuario.hora_cadastro.hora,
           novo_usuario.hora_cadastro.minuto,
           novo_usuario.hora_cadastro.segundo);
}

void cadastrarEmprestimo() {
    Emprestimo novo_emprestimo;
    Usuario *usuario;
    Livro *livro;
    int duplicado;

    if (qtd_emprestimos >= MAX_EMPRESTIMOS) {
        printf("Limite de emprestimos atingido!\n");
        return;
    }

    inicializarEmprestimo(&novo_emprestimo);
    printf("\n===== CADASTRO DE EMPRESTIMO =====\n");

    do {
        if (!lerInteiro("Codigo do emprestimo: ", &novo_emprestimo.codigo)) {
            printf("\nEmprestimo cancelado: entrada encerrada.\n");
            return;
        }

        duplicado = codigoEmprestimoExiste(emprestimos, qtd_emprestimos,
                                            novo_emprestimo.codigo);
        if (duplicado) {
            printf("Ja existe um emprestimo com esse codigo. Digite outro.\n");
        }
    } while (duplicado);

    if (!lerInteiro("Matricula do usuario: ", &novo_emprestimo.matricula_usuario)) {
        printf("\nEmprestimo cancelado: entrada encerrada.\n");
        return;
    }

    usuario = buscarUsuarioPorMatricula(usuarios, qtd_usuarios,
                                        novo_emprestimo.matricula_usuario);
    if (usuario == NULL) {
        printf("Nao existe usuario com essa matricula. Emprestimo cancelado.\n");
        return;
    }

    if (!lerInteiro("Codigo do livro: ", &novo_emprestimo.codigo_livro)) {
        printf("\nEmprestimo cancelado: entrada encerrada.\n");
        return;
    }

    livro = buscarLivroPorCodigo(livros, qtd_livros, novo_emprestimo.codigo_livro);
    if (livro == NULL) {
        printf("Nao existe livro com esse codigo. Emprestimo cancelado.\n");
        return;
    }
    if (livro->exemplares_disponiveis <= 0) {
        printf("Nao ha exemplares disponiveis desse livro.\n");
        return;
    }

    if (!lerData("Data do emprestimo:", &novo_emprestimo.data_emprestimo)) {
        printf("\nEmprestimo cancelado: entrada encerrada.\n");
        return;
    }

    novo_emprestimo.data_devolucao_prevista = novo_emprestimo.data_emprestimo;
    if (!adicionarSeteDias(&novo_emprestimo.data_devolucao_prevista)) {
        printf("Nao foi possivel calcular a data prevista de devolucao.\n");
        return;
    }
    novo_emprestimo.status = EMPRESTIMO_ATIVO;
    novo_emprestimo.renovacoes = 0;

    if (!salvarEmprestimo(&novo_emprestimo)) {
        printf("Emprestimo nao cadastrado porque nao foi possivel salvar os dados.\n");
        return;
    }

    livro->exemplares_disponiveis--;
    emprestimos[qtd_emprestimos] = novo_emprestimo;
    qtd_emprestimos++;

    printf("\nEmprestimo cadastrado com sucesso!\n");
    printf("Devolucao prevista: %02d/%02d/%04d\n",
           novo_emprestimo.data_devolucao_prevista.dia,
           novo_emprestimo.data_devolucao_prevista.mes,
           novo_emprestimo.data_devolucao_prevista.ano);
    printf("Status: EMPRESTIMO_ATIVO\n");
}

void realizarDevolucao(Emprestimo emprestimos[], int quantidade_emprestimos,
                       Livro livros[], int quantidade_livros) {
    Emprestimo *emprestimo;
    Livro *livro;
    int codigo;

    if (!lerInteiro("Codigo do emprestimo para devolucao: ", &codigo)) {
        printf("\nDevolucao cancelada: entrada encerrada.\n");
        return;
    }

    emprestimo = buscarEmprestimoPorCodigo(emprestimos, quantidade_emprestimos, codigo);
    if (emprestimo == NULL) {
        printf("Emprestimo nao encontrado.\n");
        return;
    }
    if (emprestimo->status != EMPRESTIMO_ATIVO) {
        printf("Esse emprestimo ja foi devolvido.\n");
        return;
    }

    livro = buscarLivroPorCodigo(livros, quantidade_livros,
                                 emprestimo->codigo_livro);
    if (livro == NULL) {
        printf("Erro: livro do emprestimo nao foi encontrado; devolucao nao registrada.\n");
        return;
    }
    if (livro->exemplares_disponiveis >= livro->total_exemplares) {
        printf("Erro: quantidade de exemplares disponiveis inconsistente.\n");
        return;
    }

    emprestimo->status = EMPRESTIMO_DEVOLVIDO;
    livro->exemplares_disponiveis++;
    if (!persistirEmprestimos(emprestimos, quantidade_emprestimos)) {
        emprestimo->status = EMPRESTIMO_ATIVO;
        livro->exemplares_disponiveis--;
        printf("Devolucao nao registrada; os dados em memoria foram restaurados.\n");
        return;
    }

    printf("Devolucao registrada com sucesso. O exemplar esta disponivel novamente.\n");
}

void pesquisarLivros(Livro livros[], int quantidade_livros) {
    char consulta[101];
    int opcao;
    int codigo;
    int i;
    int encontrados;
    Livro *livro;

    printf("\n===== PESQUISA DE LIVROS =====\n");
    printf("1 - Por codigo\n");
    printf("2 - Por titulo\n");
    printf("3 - Por autor\n");
    if (!lerInteiro("Escolha uma opcao: ", &opcao)) {
        printf("\nPesquisa cancelada: entrada encerrada.\n");
        return;
    }

    if (opcao == 1) {
        if (!lerInteiro("Codigo do livro: ", &codigo)) {
            printf("\nPesquisa cancelada: entrada encerrada.\n");
            return;
        }

        livro = buscarLivroPorCodigo(livros, quantidade_livros, codigo);
        if (livro == NULL) {
            printf("Livro nao encontrado.\n");
        } else {
            exibirLivro(livro);
        }
        return;
    }

    if (opcao != 2 && opcao != 3) {
        printf("Opcao invalida.\n");
        return;
    }

    if (!lerTexto(opcao == 2 ? "Titulo para pesquisar: " : "Autor para pesquisar: ",
                  consulta, sizeof(consulta))) {
        printf("\nPesquisa cancelada: entrada encerrada.\n");
        return;
    }
    if (consulta[0] == '\0') {
        printf("Informe um texto para pesquisar.\n");
        return;
    }

    encontrados = 0;
    for (i = 0; i < quantidade_livros; i++) {
        if (textoContemIgnoreCase(opcao == 2 ? livros[i].titulo : livros[i].autor,
                                  consulta)) {
            exibirLivro(&livros[i]);
            encontrados++;
        }
    }

    if (encontrados == 0) {
        printf("Nenhum livro encontrado.\n");
    }
}

void pesquisarUsuarios(Usuario usuarios[], int quantidade_usuarios) {
    char consulta[101];
    int opcao;
    int matricula;
    int i;
    int encontrados;
    Usuario *usuario;

    printf("\n===== PESQUISA DE USUARIOS =====\n");
    printf("1 - Por matricula\n");
    printf("2 - Por nome\n");
    if (!lerInteiro("Escolha uma opcao: ", &opcao)) {
        printf("\nPesquisa cancelada: entrada encerrada.\n");
        return;
    }

    if (opcao == 1) {
        if (!lerInteiro("Matricula: ", &matricula)) {
            printf("\nPesquisa cancelada: entrada encerrada.\n");
            return;
        }

        usuario = buscarUsuarioPorMatricula(usuarios, quantidade_usuarios, matricula);
        if (usuario == NULL) {
            printf("Usuario nao encontrado.\n");
        } else {
            exibirUsuario(usuario);
        }
        return;
    }

    if (opcao != 2) {
        printf("Opcao invalida.\n");
        return;
    }

    if (!lerTexto("Nome para pesquisar: ", consulta, sizeof(consulta))) {
        printf("\nPesquisa cancelada: entrada encerrada.\n");
        return;
    }
    if (consulta[0] == '\0') {
        printf("Informe um nome para pesquisar.\n");
        return;
    }

    encontrados = 0;
    for (i = 0; i < quantidade_usuarios; i++) {
        if (textoContemIgnoreCase(usuarios[i].nome, consulta)) {
            exibirUsuario(&usuarios[i]);
            encontrados++;
        }
    }

    if (encontrados == 0) {
        printf("Nenhum usuario encontrado.\n");
    }
}

void listarEmprestimosAtivos(Emprestimo emprestimos[], int quantidade_emprestimos,
                             Usuario usuarios[], int quantidade_usuarios,
                             Livro livros[], int quantidade_livros) {
    int i;
    int encontrados = 0;

    printf("\n===== EMPRESTIMOS ATIVOS =====\n");
    for (i = 0; i < quantidade_emprestimos; i++) {
        if (emprestimos[i].status == EMPRESTIMO_ATIVO) {
            exibirEmprestimoAtivo(
                &emprestimos[i],
                buscarUsuarioPorMatricula(usuarios, quantidade_usuarios,
                                          emprestimos[i].matricula_usuario),
                buscarLivroPorCodigo(livros, quantidade_livros,
                                     emprestimos[i].codigo_livro));
            encontrados++;
        }
    }

    if (encontrados == 0) {
        printf("Nenhum emprestimo ativo.\n");
    }
}

void relatorioLivrosMaisEmprestados(Emprestimo emprestimos[], int quantidade_emprestimos,
                                    Livro livros[], int quantidade_livros) {
    int quantidades[MAX_LIVROS] = {0};
    int indices[MAX_LIVROS];
    int i;
    int j;
    int indice_livro;
    int temporario;

    printf("\n===== LIVROS MAIS EMPRESTADOS =====\n");
    for (i = 0; i < quantidade_livros; i++) {
        indices[i] = i;
    }

    for (i = 0; i < quantidade_emprestimos; i++) {
        /* Conta emprestimos devolvidos tambem: o relatorio mede o historico total. */
        for (j = 0; j < quantidade_livros; j++) {
            if (livros[j].codigo == emprestimos[i].codigo_livro) {
                quantidades[j]++;
                break;
            }
        }
    }

    for (i = 0; i < quantidade_livros; i++) {
        for (j = i + 1; j < quantidade_livros; j++) {
            if (quantidades[indices[j]] > quantidades[indices[i]]) {
                temporario = indices[i];
                indices[i] = indices[j];
                indices[j] = temporario;
            }
        }
    }

    indice_livro = 0;
    for (i = 0; i < quantidade_livros; i++) {
        j = indices[i];
        if (quantidades[j] == 0) {
            continue;
        }

        indice_livro++;
        printf("%d. %s (codigo %d) - %d emprestimo(s)\n",
               indice_livro, livros[j].titulo, livros[j].codigo, quantidades[j]);
    }

    if (indice_livro == 0) {
        printf("Ainda nao ha emprestimos registrados para os livros.\n");
    }
}

void relatorioUsuariosAtrasados(Emprestimo emprestimos[], int quantidade_emprestimos,
                                Usuario usuarios[], int quantidade_usuarios,
                                Livro livros[], int quantidade_livros) {
    Data hoje;
    int i;
    int j;
    int atrasos_usuario;
    int usuarios_atrasados = 0;
    int emprestimos_atrasados = 0;
    Livro *livro;

    printf("\n===== USUARIOS COM EMPRESTIMOS EM ATRASO =====\n");
    if (!obterDataAtual(&hoje)) {
        printf("Relatorio cancelado: nao foi possivel obter a data atual.\n");
        return;
    }

    for (i = 0; i < quantidade_usuarios; i++) {
        atrasos_usuario = 0;
        for (j = 0; j < quantidade_emprestimos; j++) {
            if (emprestimos[j].status == EMPRESTIMO_ATIVO &&
                emprestimos[j].matricula_usuario == usuarios[i].matricula &&
                /* A data de hoje nao conta como atraso; so vencimentos anteriores. */
                compararDatas(emprestimos[j].data_devolucao_prevista, hoje) < 0) {
                atrasos_usuario++;
            }
        }

        if (atrasos_usuario == 0) {
            continue;
        }

        usuarios_atrasados++;
        emprestimos_atrasados += atrasos_usuario;
        exibirUsuario(&usuarios[i]);
        for (j = 0; j < quantidade_emprestimos; j++) {
            if (emprestimos[j].status != EMPRESTIMO_ATIVO ||
                emprestimos[j].matricula_usuario != usuarios[i].matricula ||
                compararDatas(emprestimos[j].data_devolucao_prevista, hoje) >= 0) {
                continue;
            }

            livro = buscarLivroPorCodigo(livros, quantidade_livros,
                                         emprestimos[j].codigo_livro);
            printf("  Emprestimo %d | Livro: %s | Devolucao prevista: %02d/%02d/%04d\n",
                   emprestimos[j].codigo,
                   livro != NULL ? livro->titulo : "nao encontrado",
                   emprestimos[j].data_devolucao_prevista.dia,
                   emprestimos[j].data_devolucao_prevista.mes,
                   emprestimos[j].data_devolucao_prevista.ano);
        }
    }

    if (usuarios_atrasados == 0) {
        printf("Nenhum usuario possui emprestimos em atraso.\n");
    } else {
        printf("Total: %d usuario(s), %d emprestimo(s) em atraso.\n",
               usuarios_atrasados, emprestimos_atrasados);
    }
}

void renovarEmprestimo(Emprestimo emprestimos[], int quantidade_emprestimos) {
    Emprestimo *emprestimo;
    Data hoje;
    Data novo_prazo;
    Data prazo_anterior;
    int codigo;
    long long renovacoes_anteriores;

    if (!lerInteiro("Codigo do emprestimo para renovar: ", &codigo)) {
        printf("\nRenovacao cancelada: entrada encerrada.\n");
        return;
    }

    emprestimo = buscarEmprestimoPorCodigo(emprestimos, quantidade_emprestimos,
                                           codigo);
    if (emprestimo == NULL) {
        printf("Emprestimo nao encontrado.\n");
        return;
    }
    if (emprestimo->status != EMPRESTIMO_ATIVO) {
        printf("Emprestimo devolvido nao pode ser renovado.\n");
        return;
    }
    if (!obterDataAtual(&hoje)) {
        printf("Renovacao cancelada: nao foi possivel obter a data atual.\n");
        return;
    }
    if (compararDatas(emprestimo->data_devolucao_prevista, hoje) < 0) {
        printf("Emprestimo em atraso nao pode ser renovado.\n");
        return;
    }
    /* A renovacao soma sete dias ao prazo vigente, nao a data inicial do emprestimo. */
    prazo_anterior = emprestimo->data_devolucao_prevista;
    novo_prazo = prazo_anterior;
    if (!adicionarSeteDias(&novo_prazo)) {
        printf("Nao foi possivel calcular o novo prazo de devolucao.\n");
        return;
    }

    renovacoes_anteriores = emprestimo->renovacoes;
    emprestimo->data_devolucao_prevista = novo_prazo;
    emprestimo->renovacoes++;
    if (!persistirEmprestimos(emprestimos, quantidade_emprestimos)) {
        /* Desfaz a alteracao em memoria se a nova versao nao foi persistida. */
        emprestimo->data_devolucao_prevista = prazo_anterior;
        emprestimo->renovacoes = renovacoes_anteriores;
        printf("Renovacao nao salva; os dados em memoria foram restaurados.\n");
        return;
    }

    printf("Emprestimo renovado com sucesso. Novo prazo: %02d/%02d/%04d\n",
           novo_prazo.dia, novo_prazo.mes, novo_prazo.ano);
}

void menuRelatoriosRenovacoes(Emprestimo emprestimos[], int quantidade_emprestimos,
                              Usuario usuarios[], int quantidade_usuarios,
                              Livro livros[], int quantidade_livros) {
    int opcao;

    printf("\n===== RELATORIOS E RENOVACOES =====\n");
    printf("1 - Livros mais emprestados\n");
    printf("2 - Usuarios com emprestimos em atraso\n");
    printf("3 - Renovar emprestimo\n");
    printf("0 - Voltar\n");
    if (!lerInteiro("Escolha uma opcao: ", &opcao)) {
        printf("\nOperacao cancelada: entrada encerrada.\n");
        return;
    }

    switch (opcao) {
        case 1:
            relatorioLivrosMaisEmprestados(emprestimos, quantidade_emprestimos,
                                           livros, quantidade_livros);
            break;
        case 2:
            relatorioUsuariosAtrasados(emprestimos, quantidade_emprestimos,
                                       usuarios, quantidade_usuarios,
                                       livros, quantidade_livros);
            break;
        case 3:
            renovarEmprestimo(emprestimos, quantidade_emprestimos);
            break;
        case 0:
            break;
        default:
            printf("Opcao invalida.\n");
    }
}

void executarMenu() {
    int opcao;

    do {
        exibirMenu();
        if (!lerInteiro("", &opcao)) {
            printf("\nEntrada encerrada. Finalizando o sistema...\n");
            return;
        }

        switch(opcao) {
            case 1:
                cadastrarLivro();
                aguardarEnter();
                break;

            case 2:
                cadastrarUsuario();
                aguardarEnter();
                break;

            case 3:
                cadastrarEmprestimo();
                aguardarEnter();
                break;

            case 4:
                realizarDevolucao(emprestimos, qtd_emprestimos,
                                  livros, qtd_livros);
                aguardarEnter();
                break;

            case 5:
                menuRelatoriosRenovacoes(emprestimos, qtd_emprestimos,
                                         usuarios, qtd_usuarios,
                                         livros, qtd_livros);
                aguardarEnter();
                break;

            case 6:
                pesquisarLivros(livros, qtd_livros);
                aguardarEnter();
                break;

            case 7:
                pesquisarUsuarios(usuarios, qtd_usuarios);
                aguardarEnter();
                break;

            case 8:
                listarEmprestimosAtivos(emprestimos, qtd_emprestimos,
                                        usuarios, qtd_usuarios,
                                        livros, qtd_livros);
                aguardarEnter();
                break;

            case 0:
                printf("Encerrando o sistema...\n");
                break;
                

            default:
                printf("Opcao invalida!\n");
        }

    } while(opcao != 0);
}

void aguardarEnter() {
    char entrada[128];

    printf("\nPressione ENTER para voltar ao menu...");
    if (!lerTexto("", entrada, sizeof(entrada))) {
        printf("\n");
    }
}

void cadastrarLivro() {
    Livro novo_livro;
    int duplicado;

    if (qtd_livros >= MAX_LIVROS) {
        printf("Limite de livros atingido!\n");
        return;
    }

    inicializarLivro(&novo_livro);

    printf("\n===== CADASTRO DE LIVRO =====\n");

    do {
        if (!lerInteiro("Codigo: ", &novo_livro.codigo)) {
            printf("\nCadastro cancelado: entrada encerrada.\n");
            return;
        }

        duplicado = codigoLivroExiste(livros, qtd_livros, novo_livro.codigo);

        if (duplicado) {
            printf("Ja existe um livro com esse codigo. Digite outro.\n");
        }
    } while (duplicado);

    if (!lerTexto("Titulo: ", novo_livro.titulo, sizeof(novo_livro.titulo)) ||
        !lerTexto("Autor: ", novo_livro.autor, sizeof(novo_livro.autor)) ||
        !lerTexto("Editora: ", novo_livro.editora, sizeof(novo_livro.editora)) ||
        !lerInteiro("Ano de publicacao: ", &novo_livro.ano_publicacao) ||
        !lerInteiro("Quantidade de exemplares: ", &novo_livro.total_exemplares)) {
        printf("\nCadastro cancelado: entrada encerrada.\n");
        return;
    }

    novo_livro.exemplares_disponiveis = novo_livro.total_exemplares;
    if (!salvarLivro(&novo_livro)) {
        printf("Livro nao cadastrado porque nao foi possivel salvar os dados.\n");
        return;
    }

    livros[qtd_livros] = novo_livro;
    qtd_livros++;

    printf("\nLivro cadastrado com sucesso!\n");
}

