from pathlib import Path
from collections import defaultdict
import csv
import hashlib
import json
import statistics
import sys
import importlib.util

PASTA = Path(__file__).resolve().parent
CHAVE = ['ensaio', 'configuracao', 'modo', 'operacao']
CONTAGENS = ['comparacoes', 'comparacoes_ordenacao', 'rotacoes', 'colisoes', 'realocacoes',
             'nos_visitados', 'regioes_visitadas', 'arestas_examinadas', 'passos_representante']

# confere se a coleta terminou e se o arquivo está intacto antes de carregar suas medições
def ler(pasta, modo):
    registro = json.loads((pasta / (modo + '_coleta.json')).read_text(encoding='utf-8'))
    if registro['status'] != 'concluida':
        raise ValueError('Coleta incompleta: ' + modo)
    arquivo = pasta / (modo + '_medidas.csv')
    if hashlib.sha256(arquivo.read_bytes()).hexdigest() != registro['csv_sha256']:
        raise ValueError('O CSV foi alterado depois da coleta: ' + modo)
    with arquivo.open(encoding='utf-8', newline='') as entrada:
        linhas = list(csv.DictReader(entrada))
    return registro, linhas

# reúne os campos que identificam o grupo de uma medição
def chave(linha):
    valores = []
    for campo in CHAVE:
        valores.append(linha[campo])
    return tuple(valores)

# ordena os valores e calcula o ponto pedido fazendo a proporção entre os vizinhos
def percentil(valores, fracao):
    ordem = sorted(valores)
    posicao = (len(ordem) - 1) * fracao
    indice = int(posicao)
    if indice + 1 == len(ordem):
        return ordem[indice]
    return ordem[indice] + (ordem[indice + 1] - ordem[indice]) * (posicao - indice)

# junta os lotes de uma mesma configuração e repetição somando tempos, operações e contagens
def agrupar(linhas):
    grupos = defaultdict(dict)
    for linha in linhas:
        grupo = grupos[chave(linha)]
        repeticao = int(linha['repeticao'])
        if repeticao not in grupo:
            grupo[repeticao] = {'tempo_ns': 0, 'operacoes': 0, 'resultados': 0, 'ultimo': linha}
            for campo in CONTAGENS:
                grupo[repeticao][campo] = 0
        acumulado = grupo[repeticao]
        acumulado['tempo_ns'] = acumulado['tempo_ns'] + float(linha['tempo_ns'])
        acumulado['operacoes'] = acumulado['operacoes'] + int(linha['operacoes'])
        acumulado['resultados'] = acumulado['resultados'] + int(linha['resultados'])
        acumulado['ultimo'] = linha
        for campo in CONTAGENS:
            acumulado[campo] = acumulado[campo] + int(linha[campo])
    return grupos

# calcula medianas, quartis e contagens por operação a partir das repetições coletadas
def resumir(tempos, contadores):
    grupos = agrupar(tempos)
    grupos_contadores = agrupar(contadores)
    resumo = []
    for identificacao in sorted(grupos):
        linha = dict(zip(CHAVE, identificacao))
        medias = []
        totais = []
        memorias = []
        alturas = []
        respostas = []
        for coleta in grupos[identificacao].values():
            medias.append(coleta['tempo_ns'] / coleta['operacoes'] / 1000)
            totais.append(coleta['tempo_ns'] / 1000000)
            memorias.append(int(coleta['ultimo']['memoria_bytes']))
            alturas.append(int(coleta['ultimo']['altura']))
            respostas.append(coleta['resultados'] / coleta['operacoes'])
        linha.update({'repeticoes': len(medias), 'mediana_us': statistics.median(medias),
                      'q1_us': percentil(medias, 0.25), 'q3_us': percentil(medias, 0.75),
                      'minimo_us': min(medias), 'maximo_us': max(medias),
                      'total_mediano_ms': statistics.median(totais),
                      'memoria_final_mediana_bytes': statistics.median(memorias),
                      'altura_final_mediana': statistics.median(alturas),
                      'resultados_medios_mediana': statistics.median(respostas)})
        if identificacao not in grupos_contadores:
            raise ValueError('Faltam contadores para ' + str(identificacao))
        for campo in CONTAGENS:
            taxas = []
            for coleta in grupos_contadores[identificacao].values():
                taxas.append(coleta[campo] / coleta['operacoes'])
            linha[campo + '_por_operacao'] = statistics.median(taxas)
        resumo.append(linha)
    return resumo

# formata o número com três casas decimais e vírgula no lugar do ponto
def numero(valor):
    return f'{valor:.3f}'.replace('.', ',')

# monta uma tabela de texto usando as colunas e os títulos recebidos
def tabela(linhas, campos, titulos):
    texto = ['| ' + ' | '.join(titulos) + ' |', '| ' + ' | '.join(['---'] * len(campos)) + ' |']
    for linha in linhas:
        celulas = []
        for campo in campos:
            valor = linha[campo]
            if isinstance(valor, float):
                valor = numero(valor)
            celulas.append(str(valor))
        texto.append('| ' + ' | '.join(celulas) + ' |')
    return '\n'.join(texto)

# separa as linhas que correspondem ao ensaio, à configuração e à operação pedidos
def selecionar(resumo, ensaio, configuracao=None, operacao=None):
    linhas = []
    for linha in resumo:
        if linha['ensaio'] != ensaio:
            continue
        if configuracao is not None and linha['configuracao'] != configuracao:
            continue
        if operacao is not None and linha['operacao'] != operacao:
            continue
        linhas.append(linha)
    return linhas

# monta frases com os tempos dos dois modos para facilitar a comparação
def comparar(linhas):
    pares = defaultdict(dict)
    for linha in linhas:
        pares[(linha['configuracao'], linha['operacao'])][linha['modo']] = linha
    frases = []
    for identificacao, par in sorted(pares.items()):
        if 'A' in par and 'H' in par:
            a = par['A']['mediana_us']
            h = par['H']['mediana_us']
            frases.append(f"Em {identificacao[0]}, {identificacao[1]} apresentou {numero(a)} µs em A e {numero(h)} µs em H.")
    return ' '.join(frases)

# gera os gráficos a partir das medições quando a biblioteca de gráficos está disponível
def graficos(pasta, resumo, tempos):
    if importlib.util.find_spec('matplotlib') is None:
        return []
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    arquivos = []
    plt.rcParams.update({'font.size': 10, 'axes.spines.top': False, 'axes.spines.right': False})
    cores = {'A': '#235789', 'H': '#c75b39', 'DSU': '#235789', 'BFS': '#c75b39'}
    fig, eixos = plt.subplots(1, 2, figsize=(12, 4.6), layout='constrained')
    operacoes = ['inserir', 'remover', 'BP_presente', 'BP_ausente', 'BF_estreita', 'BF_total']
    for eixo, d in zip(eixos, [0, 1]):
        config = 'n8192_d' + str(d)
        for posicao, modo in enumerate(['A', 'H']):
            xs = []
            ys = []
            baixos = []
            altos = []
            for i, op in enumerate(operacoes):
                for linha in selecionar(resumo, 'indice', config, op):
                    if linha['modo'] == modo:
                        xs.append(i - 0.18 + posicao * 0.36)
                        ys.append(linha['mediana_us'])
                        baixos.append(linha['mediana_us'] - linha['q1_us'])
                        altos.append(linha['q3_us'] - linha['mediana_us'])
            eixo.bar(xs, ys, width=0.34, label=modo, color=cores[modo], yerr=[baixos, altos], capsize=2)
        eixo.set_xticks(range(len(operacoes)), operacoes, rotation=35, ha='right')
        eixo.set_yscale('log')
        eixo.set_ylabel('Tempo por operação (µs, escala log)')
        titulo = '8.192 clientes; poderes distintos'
        if d == 1:
            titulo = '8.192 clientes; todos com o mesmo poder'
        eixo.set_title(titulo)
        eixo.legend()
    fig.savefig(pasta / '01_indice.png', dpi=180)
    plt.close(fig)
    arquivos.append('01_indice.png')

    fig, eixos = plt.subplots(1, 2, figsize=(11, 4.4), layout='constrained')
    for eixo, regime in zip(eixos, ['entradas', 'equilibrada']):
        for modo in ['A', 'H']:
            etapas = []
            memorias = []
            for etapa in range(8):
                amostras = []
                for linha in tempos:
                    if (linha['ensaio'] == 'rotatividade' and linha['configuracao'] == 'n4096_d0_' + regime
                            and linha['modo'] == modo and linha['operacao'] == 'inserir' and int(linha['etapa']) == etapa):
                        amostras.append(int(linha['memoria_bytes']) / 1024)
                etapas.append(etapa + 1)
                memorias.append(statistics.median(amostras))
            eixo.plot(etapas, memorias, marker='o', color=cores[modo], label=modo)
        eixo.set_title('Rotatividade: ' + regime)
        eixo.set_xlabel('Etapa de 256 alterações')
        eixo.set_ylabel('Memória estimada do índice (KiB)')
        eixo.legend()
    fig.savefig(pasta / '02_rotatividade.png', dpi=180)
    plt.close(fig)
    arquivos.append('02_rotatividade.png')

    linhas = selecionar(resumo, 'mapa', operacao='CC_primeira')
    configs = sorted(set(linha['configuracao'] for linha in linhas))
    fig, eixo = plt.subplots(figsize=(12, 5.5), layout='constrained')
    for posicao, modo in enumerate(['DSU', 'BFS']):
        xs = []
        ys = []
        for i, config in enumerate(configs):
            for linha in linhas:
                if linha['configuracao'] == config and linha['modo'] == modo:
                    xs.append(i - 0.18 + posicao * 0.36)
                    ys.append(linha['mediana_us'])
        eixo.bar(xs, ys, width=0.34, label=modo, color=cores[modo])
    eixo.set_xticks(range(len(configs)), configs, rotation=40, ha='right')
    eixo.set_ylabel('Tempo por CC (µs, escala log)')
    eixo.set_yscale('log')
    eixo.set_title('Conectividade: primeira passagem pelas consultas')
    eixo.legend()
    fig.savefig(pasta / '03_conectividade.png', dpi=180)
    plt.close(fig)
    arquivos.append('03_conectividade.png')

    linhas = selecionar(resumo, 'perfil', operacao='TOTAL_soma')
    configs = sorted(set(linha['configuracao'] for linha in linhas))
    fig, eixo = plt.subplots(figsize=(11, 5), layout='constrained')
    for posicao, modo in enumerate(['A', 'H']):
        xs = []
        ys = []
        for i, config in enumerate(configs):
            for linha in linhas:
                if linha['configuracao'] == config and linha['modo'] == modo:
                    xs.append(i - 0.18 + posicao * 0.36)
                    ys.append(linha['total_mediano_ms'])
        eixo.bar(xs, ys, width=0.34, label=modo, color=cores[modo])
    eixo.set_xticks(range(len(configs)), configs, rotation=35, ha='right')
    eixo.set_ylabel('Soma dos intervalos medidos (ms)')
    eixo.set_title('Perfis de 2.000 comandos, sem entrada e saída')
    eixo.legend()
    fig.savefig(pasta / '04_perfis.png', dpi=180)
    plt.close(fig)
    arquivos.append('04_perfis.png')
    return arquivos

# carrega as coletas, confere suas versões e gera o resumo, as tabelas e os gráficos dos resultados
def main():
    pasta = PASTA / 'resultados'
    if len(sys.argv) > 1:
        pasta = PASTA / sys.argv[1]
    meta, tempos = ler(pasta, 'tempos')
    meta_cont, contadores = ler(pasta, 'contadores')
    for campo in ['fontes_tp_sha256', 'bancada_sha256', 'compilador', 'flags']:
        if meta[campo] != meta_cont[campo]:
            raise ValueError('As coletas nao usam a mesma versao/configuracao: ' + campo)
    resumo = resumir(tempos, contadores)
    with (pasta / 'resumo_operacoes.csv').open('w', encoding='utf-8', newline='') as arquivo:
        escritor = csv.DictWriter(arquivo, fieldnames=list(resumo[0]))
        escritor.writeheader()
        escritor.writerows(resumo)
    figuras = graficos(pasta, resumo, tempos)
    texto = ['# Análise experimental — Consultoria Trombaferro',
             '## Ambiente e método',
             'Sistema: ' + meta['sistema'] + '. Processador informado pelo ambiente: ' + meta['processador'] + '.',
             'Compilador: ' + meta['compilador'] + '. Opções: ' + ' '.join(meta['flags']) + '.',
             f"Foram realizadas {meta['repeticoes']} repetições de tempos, com contadores desativados, e {meta_cont['repeticoes']} de contadores. "
             'As tabelas apresentam a mediana dos tempos médios por operação. O CSV de resumo também contém quartis e extremos. '
             'Nas cargas de rotatividade, os lotes de uma mesma repetição são agregados antes do cálculo da mediana.',
             'As entradas são iguais entre alternativas e a ordem A/H ou DSU/BFS alterna entre repetições. '
             'Sementes diferentes representam variação da entrada e da execução. Os contadores da coleta separada não devem ser tratados como a mediana das cinco sementes.',
             'O relógio e sua calibração estão nos arquivos de log. O custo de um intervalo vazio não foi subtraído dos tempos. '
             'Operações isoladas usam lotes; nos perfis mistos, cada comando tem um intervalo próprio. '
             'A soma desses intervalos exclui geração de dados, validações, impressão e leitura de comandos, mas inclui a sobrecarga das marcações.',
             'Os CSVs brutos guardam os parâmetros e a contagem de operações de cada lote; a metodologia também está descrita no PDF da documentação.',
             '## Índice: inserção, remoção e consultas']
    escolhidas = []
    for config in ['n8192_d0', 'n8192_d32', 'n8192_d1']:
        escolhidas.extend(selecionar(resumo, 'indice', config))
    texto.append(tabela(escolhidas, ['configuracao', 'modo', 'operacao', 'mediana_us', 'q1_us', 'q3_us'],
                        ['Configuração', 'Modo', 'Operação', 'Mediana (µs)', 'Q1', 'Q3']))
    texto.append('Na AVL, a ordem por poder e ID permite devolver uma faixa sem ordenar novamente a resposta. '
                 'No hash, BP visita o balde correspondente, enquanto BF examina os baldes e ordena os resultados. '
                 'Poderes repetidos concentram clientes na mesma lista. Por isso, o custo de BP depende também do tamanho da resposta e da ordenação, e a remoção depende da posição do cliente na lista.')
    texto.append(comparar(selecionar(resumo, 'indice', 'n8192_d0', 'remover')))
    texto.append(comparar(selecionar(resumo, 'indice', 'n8192_d1', 'remover')))
    texto.append('## Migração')
    texto.append(tabela(selecionar(resumo, 'migracao'), ['configuracao', 'modo', 'operacao', 'mediana_us'],
                        ['Configuração', 'Origem', 'Destino', 'Tempo (µs)']))
    texto.append('A migração inclui coleta das entradas, construção do destino e liberação da origem. '
                 'A→H aproveita o percurso da AVL e insere em baldes. H→A inclui a ordenação da coleta do hash e inserções AVL. '
                 'O algoritmo atual não constrói a árvore diretamente a partir de um vetor ordenado.')
    texto.append('## Rotatividade')
    rot = selecionar(resumo, 'rotatividade')
    texto.append(tabela(rot, ['configuracao', 'modo', 'operacao', 'mediana_us', 'comparacoes_por_operacao', 'rotacoes_por_operacao', 'colisoes_por_operacao'],
                        ['Configuração', 'Modo', 'Operação', 'µs', 'Comparações/op.', 'Rotações/op.', 'Colisões/op.']))
    texto.append('Cada etapa contém 256 alterações. Na carga de entradas, todas são inserções. '
                 'Na carga equilibrada, há 128 remoções seguidas de 128 inserções. O tamanho volta ao inicial no fim de cada etapa, '
                 'mas fica temporariamente menor durante as remoções. A carga de entradas cresce, portanto os custos finais não correspondem ao mesmo número de clientes ativos. '
                 'A remoção segue a antiguidade do ID, sem encerrar clientes da fila dos perfis. Com poderes iguais, essa escolha também determina a posição percorrida no balde. '
                 'A comparação não deve ser generalizada para toda política de remoção.')
    texto.append('## Perfis de carga')
    texto.append(tabela(selecionar(resumo, 'perfil', operacao='TOTAL_soma'),
                        ['configuracao', 'modo', 'total_mediano_ms', 'memoria_final_mediana_bytes'],
                        ['Configuração', 'Modo', 'Soma dos tempos (ms)', 'Memória final estimada (bytes)']))
    texto.append('O perfil de atualizações contém 30% C, 25% D, 25% F, 10% Z, 4% BP, 3% BF e 3% CC. '
                 'O de consultas contém 5% C, 4% D, 4% F, 7% Z, 30% BP, 30% BF e 20% CC. '
                 'Os custos de cada comando estão no CSV de resumo. C inclui a construção real da build e o cadastro, enquanto os ensaios isolados medem apenas o índice. '
                 'Uma estrutura rápida em BP pode perder vantagem quando BF passa a ser frequente. F e Z usam o mesmo heap nos dois modos; diferenças pequenas nessas operações não são efeitos diretos do índice.')
    texto.append('## Construção e consulta do mapa')
    mapa = selecionar(resumo, 'mapa')
    texto.append(tabela(mapa, ['configuracao', 'modo', 'operacao', 'mediana_us', 'regioes_visitadas_por_operacao', 'arestas_examinadas_por_operacao', 'passos_representante_por_operacao'],
                        ['Configuração', 'Método', 'Operação', 'µs', 'Regiões/CC', 'Entradas de rota/CC', 'Passos DSU/op.']))
    texto.append('A construção BFS guarda somente as listas. A construção DSU guarda as mesmas listas e mantém também os conjuntos disjuntos. '
                 'Cada repetição usa as duas ordens de execução; os tempos são agregados dentro dela. construir_conjuntos mede os conjuntos isolados, sem listas ou nomes. '
                 'A preparação dos vetores auxiliares de BFS é registrada à parte. Nas consultas, os vetores são reutilizados por marcação de geração, sem zerar todo o vetor a cada chamada. '
                 'As regiões visitadas são as descobertas pela BFS, incluindo a origem. Uma rota não direcionada possui duas entradas de adjacência; o contador mede as entradas examinadas.')
    texto.append('DSU responde comparando representantes, após pagar as uniões na construção. BFS depende do destino, da conectividade e da ordem das listas. '
                 'Uma densidade maior pode ampliar o número de vizinhos examinados, mas também permitir encontrar o destino mais cedo. '
                 'Nos mapas separados, consultas entre componentes obrigam BFS a esgotar o componente da origem. '
                 'A primeira passagem já recebe um DSU construído com compressão durante as uniões; ela não representa uma árvore sem compressão nem uma cache comprovadamente fria.')
    texto.append('## Memória')
    texto.append('Os valores são estimativas baseadas em sizeof, nós alocados e capacidades dos vetores. '
                 'Não são o consumo residente do processo e não incluem metadados do alocador. '
                 'Strings somam capacidade + 1 de forma conservadora, podendo superestimar armazenamento quando a implementação usa um buffer interno. '
                 'A coluna auxiliar_bytes separa o vetor de resultados ou a área de trabalho da BFS. Não há medição do pico temporário do Merge Sort ou da migração. '
                 'O hash conserva baldes após remoções. Nos perfis, clientes encerrados continuam no cadastro, conforme a implementação do programa.')
    texto.append('## Localidade de referência')
    texto.append('A AVL percorre nós ligados por ponteiros, que não precisam estar próximos na memória. '
                 'BF visita chaves em ordem lógica, mas isso não garante contiguidade física. Sua vantagem é poder podar subárvores e evitar uma ordenação posterior. '
                 'No hash, o vetor de cabeças é contíguo, porém BP escolhe uma posição pelo espalhamento; consultas sucessivas podem atingir regiões distantes desse vetor. '
                 'Dentro de um balde, volta a haver acessos indiretos por ponteiros. Poderes repetidos podem reutilizar uma mesma lista, mas aumentam o trabalho de percorrê-la.')
    texto.append(comparar(selecionar(resumo, 'indice', 'n8192_d0', 'BP_presente')))
    texto.append(comparar(selecionar(resumo, 'indice', 'n8192_d0', 'BF_estreita')))
    texto.append('Esses tempos devem ser lidos junto às contagens de nós visitados e comparações: menos tempo pode decorrer de menos trabalho, e não apenas de cache. '
                 'DSU guarda pais e tamanhos em vetor, e a compressão reduz o número de acessos. BFS usa fila e marcações contíguas, mas segue listas de adjacência encadeadas. '
                 'Consultas repetidas podem reutilizar dados, sem garantia de aceleração. A análise é qualitativa: não foram medidos acessos ou falhas de cache.')
    texto.append('## Limites e reprodução')
    texto.append('Os resultados pertencem ao ambiente identificado acima. Não houve controle de afinidade ou frequência da CPU. '
                 'Tempos próximos do custo do relógio exigem cautela, sobretudo nos perfis com marcação por comando. '
                 'A bancada usa os módulos reais do TP, mas não inclui a interpretação textual nem a impressão das respostas. '
                 'Os valores não devem ser atribuídos ao computador do aluno sem uma coleta feita nele. '
                 'Os hashes dos fontes, scripts, executáveis e CSVs permitem identificar a versão utilizada. '
                 'Mudanças nos algoritmos exigem nova compilação e nova coleta; alterações nos arquivos também são detectadas pelo controle de versão da bancada.')
    if figuras:
        texto.append('## Figuras')
        legendas = ['Tempos do índice. Barras representam medianas e hastes representam o intervalo entre Q1 e Q3.',
                    'Memória estimada ao longo das etapas. O hash pode conservar ou ampliar sua capacidade em saltos.',
                    'Consultas de conectividade. As configurações indicam número de regiões, rotas e conectividade do mapa.',
                    'Soma dos intervalos medidos nos perfis. Inclui o custo dos algoritmos e das marcações, sem entrada e saída.']
        for figura, legenda in zip(figuras, legendas):
            texto.append('![' + legenda + '](' + figura + ')\n\n' + legenda)
    (pasta / 'RELATORIO_RESULTADOS.md').write_text('\n\n'.join(texto) + '\n', encoding='utf-8')

if __name__ == '__main__':
    main()
