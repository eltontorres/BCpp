import tkinter as tk
from tkinter import ttk, scrolledtext, messagebox, simpledialog
import subprocess
import threading
import sys
import os

# ==========================================
# FUNÇÕES UTILITÁRIAS E JANELAS SECUNDÁRIAS
# ==========================================

def centralizar_janela(janela, largura, altura):
    janela.update_idletasks()
    x = (janela.winfo_screenwidth() // 2) - (largura // 2)
    y = (janela.winfo_screenheight() // 2) - (altura // 2)
    janela.geometry(f"{largura}x{altura}+{x}+{y}")

class JanelaTransacao(tk.Toplevel):
    def __init__(self, parent, meu_endereco, destino_padrao=""):
        super().__init__(parent)
        self.title("Nova Transação")
        centralizar_janela(self, 350, 250)
        self.resizable(False, False)
        self.result = None
        self.transient(parent)
        self.grab_set()

        frame = ttk.Frame(self, padding=20)
        frame.pack(fill=tk.BOTH, expand=True)

        ttk.Label(frame, text="Endereço de Origem:", font=("Segoe UI", 10, "bold")).pack(anchor="w")
        self.origem = ttk.Entry(frame, width=40)
        self.origem.insert(0, meu_endereco)
        self.origem.pack(pady=(0, 10))

        ttk.Label(frame, text="Endereço de Destino:", font=("Segoe UI", 10, "bold")).pack(anchor="w")
        self.destino = ttk.Entry(frame, width=40)
        self.destino.insert(0, destino_padrao)
        self.destino.pack(pady=(0, 10))

        ttk.Label(frame, text="Valor a transferir:", font=("Segoe UI", 10, "bold")).pack(anchor="w")
        self.valor = ttk.Entry(frame, width=40)
        self.valor.pack(pady=(0, 15))

        btn_frame = ttk.Frame(frame)
        btn_frame.pack(fill=tk.X)
        ttk.Button(btn_frame, text="Cancelar", command=self.destroy).pack(side=tk.LEFT, padx=5)
        ttk.Button(btn_frame, text="Enviar Transação", command=self.submit).pack(side=tk.RIGHT, padx=5)

    def submit(self):
        o, d, v = self.origem.get().strip(), self.destino.get().strip(), self.valor.get().strip()
        if not o or not d or not v:
            messagebox.showwarning("Aviso", "Preencha todos os campos!", parent=self)
            return
        self.result = (o, d, v)
        self.destroy()

class JanelaSaldo(tk.Toplevel):
    def __init__(self, parent, meu_endereco):
        super().__init__(parent)
        self.title("Consultar Saldo")
        centralizar_janela(self, 350, 150)
        self.resizable(False, False)
        self.result = None
        self.transient(parent)
        self.grab_set()

        frame = ttk.Frame(self, padding=20)
        frame.pack(fill=tk.BOTH, expand=True)

        ttk.Label(frame, text="Endereço da Carteira a consultar:", font=("Segoe UI", 10, "bold")).pack(anchor="w")
        self.endereco_var = tk.StringVar(value=meu_endereco)
        ttk.Entry(frame, width=40, textvariable=self.endereco_var).pack(pady=(5, 15))

        btn_frame = ttk.Frame(frame)
        btn_frame.pack(fill=tk.X)
        ttk.Button(btn_frame, text="Meu Endereço", command=lambda: self.endereco_var.set(meu_endereco)).pack(side=tk.LEFT, padx=5)
        ttk.Button(btn_frame, text="Consultar", command=self.submit).pack(side=tk.RIGHT, padx=5)

    def submit(self):
        e = self.endereco_var.get().strip()
        if e:
            self.result = e
            self.destroy()

# ==========================================
# APLICAÇÃO PRINCIPAL (GUI)
# ==========================================

class BlockchainGUI:
    def __init__(self, root):
        self.root = root
        self.meu_endereco = "Desconhecido"
        self.lendo_peers = False
        self.peers_temp = []
        self.process = None

        # 1. Configurações Iniciais (Pop-ups)
        self.root.withdraw()
        centralizar_janela(self.root, 900, 600)
        
        porta = simpledialog.askinteger("Configuração", "Em qual porta ESTE nó vai rodar?", initialvalue=5001)
        if porta is None: sys.exit()
        bootstrap = simpledialog.askstring("Rede", "IP:Porta de um nó existente (Deixe em branco se for o 1º nó):")
        
        # 2. Configuração da Janela Principal
        self.root.deiconify()
        self.root.title(f"LSD Blockchain Node - [Porta {porta}]")
        self.root.configure(bg="#f4f4f4")
        
        style = ttk.Style()
        style.theme_use('clam')
        style.configure("TButton", font=("Segoe UI", 10), padding=6)
        style.configure("Header.TLabel", font=("Segoe UI", 12, "bold"), background="#e0e0e0", padding=5)

        # 3. Layout Principal (2 Colunas Fixas)
        left_panel = tk.Frame(self.root, width=280, bg="#e0e0e0", bd=1, relief=tk.SUNKEN)
        left_panel.pack(side=tk.LEFT, fill=tk.Y, padx=10, pady=10)
        left_panel.pack_propagate(False)

        ttk.Label(left_panel, text="🛠️ Painel de Controle", style="Header.TLabel", anchor="center").pack(fill=tk.X, pady=(0, 10))
        
        ttk.Button(left_panel, text="💸 Criar Transação", command=self.action_transacao).pack(fill=tk.X, padx=15, pady=4)
        ttk.Button(left_panel, text="⛏️ Minerar Bloco", command=lambda: self.enviar_cmd("2\n")).pack(fill=tk.X, padx=15, pady=4)
        ttk.Button(left_panel, text="🔗 Ver Blockchain", command=lambda: self.enviar_cmd("3\n")).pack(fill=tk.X, padx=15, pady=4)
        ttk.Button(left_panel, text="💰 Consultar Saldo", command=self.action_saldo).pack(fill=tk.X, padx=15, pady=4)
        ttk.Button(left_panel, text="🔄 Sincronizar (Manual)", command=lambda: self.enviar_cmd("6\n")).pack(fill=tk.X, padx=15, pady=4)
        
        ttk.Label(left_panel, text="🌐 Rede P2P Ativa", style="Header.TLabel", anchor="center").pack(fill=tk.X, pady=(20, 5))
        tk.Label(left_panel, text="(Duplo clique para transferir)", font=("Segoe UI", 8, "italic"), bg="#e0e0e0", fg="#555").pack()
        
        self.lista_peers = tk.Listbox(left_panel, bg="#2c3e50", fg="white", font=("Consolas", 10), bd=0, highlightthickness=0)
        self.lista_peers.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        self.lista_peers.insert(tk.END, "A procurar peers...")
        self.lista_peers.bind('<Double-1>', self.on_peer_click)

        right_panel = tk.Frame(self.root, bg="#f4f4f4")
        right_panel.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True, padx=(0, 10), pady=10)

        ttk.Label(right_panel, text="💻 Log de Eventos do Sistema", font=("Segoe UI", 10, "bold"), background="#f4f4f4").pack(anchor="w", pady=(0, 5))
        
        self.log_area = scrolledtext.ScrolledText(right_panel, bg="#1e1e1e", fg="#00FF41", font=("Consolas", 10), wrap=tk.WORD, bd=0)
        self.log_area.pack(fill=tk.BOTH, expand=True)

        # 4. Iniciação do Processo C++
        self.iniciar_cpp(porta, bootstrap)
        self.root.after(4000, self.auto_atualizar_peers)

    # ==========================================
    # COMUNICAÇÃO COM O C++
    # ==========================================

    def iniciar_cpp(self, porta, bootstrap):
        exe = "./build/Release/blockchain_node.exe" if os.name == 'nt' else "./build/blockchain_node"
        if not os.path.exists(exe):
            messagebox.showerror("Erro Fatal", f"Executável C++ não encontrado em:\n{exe}")
            sys.exit()

        cmd = [exe, "--port", str(porta)]
        if bootstrap: cmd.extend(["--bootstrap", bootstrap])

        self.process = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)
        threading.Thread(target=self.ler_stdout, daemon=True).start()

    def enviar_cmd(self, comando):
        if self.process and self.process.poll() is None:
            self.process.stdin.write(comando)
            self.process.stdin.flush()

    def ler_stdout(self):
        while self.process.poll() is None:
            linha = self.process.stdout.readline()
            if linha:
                self.root.after(0, self.processar_linha, linha)

    # ==========================================
    # PARSER DE DADOS (O CÉREBRO DA INTERFACE)
    # ==========================================

    def processar_linha(self, linha):
        texto = linha.strip()
        if not texto: return

        # 1. CORREÇÃO DO SALDO (Destaca no Log)
        if "Saldo de" in texto:
            resultado_saldo = "Saldo de" + texto.split("Saldo de")[1]
            self.log_area.insert(tk.END, "\n" + "="*45 + "\n")
            self.log_area.insert(tk.END, f" 💰 {resultado_saldo}\n")
            self.log_area.insert(tk.END, "="*45 + "\n\n")
            self.log_area.see(tk.END)
            return

        # 2. INTERCETAR O PRÓPRIO IP
        if "Iniciando Blockchain Node" in texto and "em" in texto:
            try:
                self.meu_endereco = texto.split(" em ")[1].replace("...", "").strip()
            except: pass

        # 3. INTERCETAR A LISTA DE PEERS
        if "Peers Conectados:" in texto:
            self.lendo_peers = True
            self.peers_temp = []
            return 
            
        if getattr(self, 'lendo_peers', False):
            if texto.startswith("-"): 
                ip = texto.replace("-", "").strip()
                if ip: self.peers_temp.append(ip)
                return
            elif "===" in texto or "Escolha" in texto or texto.startswith("1."):
                self.lendo_peers = False
                self.atualizar_ui_peers()

        # 4. FILTRAR O "LIXO" DO MENU C++
        lixo = [
            "Menu de Comandos", "1. Criar transacao", "2. Minerar bloco", 
            "3. Ver blockchain", "4. Ver saldo", "5. Ver peers", 
            "6. Sincronizar", "0. Sair", "Escolha:", "=========================",
            "Digite o endereco"
        ]
        
        if not any(item in texto for item in lixo):
            self.log_area.insert(tk.END, linha)
            self.log_area.see(tk.END)

    def atualizar_ui_peers(self):
        self.lista_peers.delete(0, tk.END)
        if not self.peers_temp:
            self.lista_peers.insert(tk.END, " Sem conexões.")
        else:
            for p in self.peers_temp:
                self.lista_peers.insert(tk.END, f" 🟢 {p}")

    def auto_atualizar_peers(self):
        self.enviar_cmd("5\n")
        self.root.after(4000, self.auto_atualizar_peers)

    # ==========================================
    # AÇÕES DOS BOTÕES
    # ==========================================

    def action_transacao(self, destino_padrao=""):
        dlg = JanelaTransacao(self.root, self.meu_endereco, destino_padrao)
        self.root.wait_window(dlg)
        if dlg.result:
            o, d, v = dlg.result
            self.enviar_cmd(f"1\n{o}\n{d}\n{v}\n")

    def action_saldo(self):
        dlg = JanelaSaldo(self.root, self.meu_endereco)
        self.root.wait_window(dlg)
        if dlg.result:
            self.enviar_cmd(f"4\n{dlg.result}\n")

    def on_peer_click(self, event):
        selecao = self.lista_peers.curselection()
        if selecao:
            item = self.lista_peers.get(selecao[0])
            if "🟢" in item:
                ip = item.replace("🟢", "").strip()
                self.action_transacao(destino_padrao=ip)

    def fechar(self):
        self.enviar_cmd("0\n")
        self.root.destroy()

if __name__ == "__main__":
    root = tk.Tk()
    app = BlockchainGUI(root)
    root.protocol("WM_DELETE_WINDOW", app.fechar)
    root.mainloop()