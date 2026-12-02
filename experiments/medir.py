from pathlib import Path
from datetime import datetime
import hashlib
import json
import os
import shutil
import subprocess
import sys
from preparar import PASTA, GERADOS, EXT, hashes, arquivos_tp, arquivos_bancada

# confere a versão dos arquivos, guarda a coleta anterior e executa a bancada registrando seus resultados
def main():
    modo = 'tempos'
    if len(sys.argv) > 1:
        modo = sys.argv[1]
    if modo not in ['tempos', 'contadores']:
        sys.exit('Use: python medir.py tempos 5 ou python medir.py contadores 1')
    repeticoes = 5
    if modo == 'contadores':
        repeticoes = 1
    if len(sys.argv) > 2:
        repeticoes = int(sys.argv[2])
    if repeticoes < 1:
        sys.exit('A quantidade de repeticoes deve ser positiva.')
    destino = PASTA / 'resultados'
    if len(sys.argv) > 3:
        destino = PASTA / sys.argv[3]
    destino.mkdir(parents=True, exist_ok=True)
    ambiente = GERADOS / 'ambiente.json'
    if not ambiente.is_file():
        sys.exit('Execute primeiro python preparar.py.')
    dados = json.loads(ambiente.read_text(encoding='utf-8'))
    tp = Path(dados['tp'])
    if hashes(arquivos_tp(tp), tp) != dados['fontes_tp_sha256']:
        sys.exit('O TP mudou. Execute preparar.py novamente.')
    if hashes(arquivos_bancada(), PASTA) != dados['bancada_sha256']:
        sys.exit('A bancada mudou. Execute preparar.py novamente.')
    exe = GERADOS / ('bancada_' + modo + EXT)
    if not exe.is_file() or hashlib.sha256(exe.read_bytes()).hexdigest() != dados['executaveis_sha256'][modo]:
        sys.exit('Executavel ausente ou alterado. Execute preparar.py novamente.')
    anteriores = []
    for nome in [modo + '_medidas.csv', modo + '_coleta.json', modo + '_log.txt']:
        arquivo = destino / nome
        if arquivo.exists():
            anteriores.append(arquivo)
    if anteriores:
        backup = destino / 'anteriores' / (datetime.now().strftime('%Y%m%d_%H%M%S_%f') + '_' + modo)
        backup.mkdir(parents=True)
        for arquivo in anteriores:
            shutil.move(str(arquivo), str(backup / arquivo.name))
    registro = dict(dados)
    registro.update({'modo': modo, 'repeticoes': repeticoes, 'inicio': datetime.now().astimezone().isoformat(),
                     'status': 'em_execucao', 'diretorio_resultados': str(destino)})
    arquivo_registro = destino / (modo + '_coleta.json')

    # grava o estado atual da coleta no arquivo de registro
    def salvar():
        arquivo_registro.write_text(json.dumps(registro, indent=2, ensure_ascii=False), encoding='utf-8')

    salvar()
    cmd = [str(exe), str(destino / modo), str(repeticoes)]
    with (destino / (modo + '_log.txt')).open('w', encoding='utf-8') as log:
        processo = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                    text=True, encoding='utf-8', errors='replace', cwd=PASTA)
        for linha in processo.stdout:
            print(linha, end='', flush=True)
            log.write(linha)
            log.flush()
        codigo = processo.wait()
    registro['codigo_saida'] = codigo
    registro['fim'] = datetime.now().astimezone().isoformat()
    registro['status'] = 'falhou'
    if codigo == 0:
        registro['status'] = 'concluida'
        csv = destino / (modo + '_medidas.csv')
        registro['csv_sha256'] = hashlib.sha256(csv.read_bytes()).hexdigest()
    salvar()
    if codigo != 0:
        sys.exit('A coleta falhou. Confira o log acima.')

if __name__ == '__main__':
    main()
