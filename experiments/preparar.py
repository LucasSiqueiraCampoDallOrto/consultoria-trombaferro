from pathlib import Path
import hashlib
import json
import os
import platform
import shutil
import subprocess
import sys

PASTA = Path(__file__).resolve().parent
GERADOS = PASTA / 'gerados'
EXT = ''
if os.name == 'nt':
    EXT = '.exe'

# calcula a assinatura de cada arquivo para identificar a versão usada nos experimentos
def hashes(arquivos, raiz):
    resultado = {}
    for arquivo in arquivos:
        resultado[arquivo.relative_to(raiz).as_posix()] = hashlib.sha256(arquivo.read_bytes()).hexdigest()
    return resultado

# reúne os fontes, os cabeçalhos e o arquivo de compilação do projeto
def arquivos_tp(tp):
    return sorted((tp / 'src').glob('*.cpp')) + sorted((tp / 'include').glob('*.h')) + [tp / 'Makefile']

# reúne os arquivos da análise que precisam ser identificados antes da coleta
def arquivos_bancada():
    return sorted(PASTA.glob('*.cpp')) + sorted(PASTA.glob('*.h')) + sorted(PASTA.glob('*.py'))

# consulta o sistema, o processador e a memória para registrar o ambiente da medição
def informacoes_maquina():
    dados = {'sistema': platform.platform(), 'arquitetura_python': platform.machine(),
             'processador': platform.processor(), 'python': platform.python_version()}
    if os.name == 'nt':
        comando = ['powershell', '-NoProfile', '-Command',
                   '[PSCustomObject]@{CPU=(Get-CimInstance Win32_Processor).Name; RAM=(Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory} | ConvertTo-Json -Compress']
        processo = subprocess.run(comando, text=True, capture_output=True)
        if processo.returncode == 0 and processo.stdout.strip():
            dados['hardware'] = json.loads(processo.stdout)
        else:
            dados['hardware'] = 'Não foi possível obter CPU/RAM automaticamente.'
    else:
        cpuinfo = Path('/proc/cpuinfo')
        if cpuinfo.is_file():
            for linha in cpuinfo.read_text().splitlines():
                if linha.startswith('model name'):
                    dados['processador'] = linha.split(':', 1)[1].strip()
                    break
        if hasattr(os, 'sysconf'):
            if 'SC_PHYS_PAGES' in os.sysconf_names and 'SC_PAGE_SIZE' in os.sysconf_names:
                dados['ram_bytes_visiveis'] = os.sysconf('SC_PHYS_PAGES') * os.sysconf('SC_PAGE_SIZE')
    return dados

# compila a bancada com e sem contadores, confere a instrumentação e registra os arquivos e o ambiente usados
def main():
    tp = PASTA.parent
    if len(sys.argv) > 1:
        tp = Path(sys.argv[1]).expanduser().resolve()
    if not (tp / 'include/instrumentacao.h').is_file():
        sys.exit('Use a pasta TP atualizada deste pacote. Exemplo: python preparar.py "caminho da pasta TP"')
    compilador = shutil.which('g++')
    if compilador is None:
        sys.exit('g++ nao encontrado no terminal atual.')
    GERADOS.mkdir(exist_ok=True)
    fontes = arquivos_tp(tp)
    antes = hashes(fontes, tp)
    flags = ['-std=c++11', '-O2', '-Wall', '-Wextra', '-pedantic']
    comandos = []
    for modo, contadores in [('tempos', 0), ('contadores', 1)]:
        pasta_obj = GERADOS / modo
        pasta_obj.mkdir(exist_ok=True)
        objetos = []
        for fonte in sorted((tp / 'src').glob('*.cpp')):
            if fonte.name == 'main.cpp':
                continue
            objeto = pasta_obj / (fonte.stem + '.o')
            cmd = [compilador] + flags + ['-DTP2_CONTADORES=' + str(contadores), '-I', str(tp / 'include'),
                                         '-c', str(fonte), '-o', str(objeto)]
            subprocess.run(cmd, check=True)
            comandos.append(cmd)
            objetos.append(str(objeto))
        programas = [('bancada_' + modo, PASTA / 'bancada.cpp'),
                     ('instrumentacao_' + modo, PASTA / 'validar_instrumentacao.cpp')]
        for nome, fonte in programas:
            exe = GERADOS / (nome + EXT)
            cmd = [compilador] + flags + ['-DTP2_CONTADORES=' + str(contadores), '-I', str(tp / 'include'),
                                         '-I', str(PASTA), str(fonte)] + objetos + ['-o', str(exe)]
            subprocess.run(cmd, check=True)
            comandos.append(cmd)
        subprocess.run([str(GERADOS / ('instrumentacao_' + modo + EXT))], check=True)
    if hashes(fontes, tp) != antes:
        sys.exit('Os fontes mudaram durante a compilacao. Execute novamente.')
    dados = informacoes_maquina()
    dados.update({'tp': str(tp), 'fontes_tp_sha256': antes,
                  'bancada_sha256': hashes(arquivos_bancada(), PASTA),
                  'compilador': subprocess.check_output([compilador, '--version'], text=True).splitlines()[0],
                  'flags': flags, 'comandos': comandos, 'instrumentacao_verificada': True})
    dados['executaveis_sha256'] = {}
    for modo in ['tempos', 'contadores']:
        exe = GERADOS / ('bancada_' + modo + EXT)
        dados['executaveis_sha256'][modo] = hashlib.sha256(exe.read_bytes()).hexdigest()
    (GERADOS / 'ambiente.json').write_text(json.dumps(dados, indent=2, ensure_ascii=False), encoding='utf-8')

if __name__ == '__main__':
    main()
