import tkinter as tk
from tkinter import ttk, scrolledtext, messagebox, simpledialog
import subprocess
import threading
import sys
import os
from datetime import datetime
import re

# ==========================================
# FUNÇÕES UTILITÁRIAS E JANELAS SECUNDÁRIAS
# ==========================================

def centralizar_janela(janela, largura, altura):
    janela.update_idletasks()
    x = (janela.winfo_screenwidth() // 2) - (largura // 2)
    y = (janela.winfo_screenheight() // 2) - (altura // 2)
    janela.geometry(f"{largura}x{altura}+{x}+{y}")

class JanelaConfiguracao(tk.Toplevel):
    def __init__(self, parent):
        super().__init__(parent)
        self.title("Inicialização do Nó LSD")
        centralizar_janela(self, 400, 220)
        self.resizable(False, False)
        self.result = None
        self.protocol("WM_DELETE_WINDOW", self.cancelar)
        
        self.transient(parent)
        self.grab_set()

        frame = ttk.Frame(self, padding=20)
        frame.pack(fill=tk.BOTH, expand=True)

        ttk.Label(frame, text="🚀 Configuração da Rede Blockchain", font=("Helvetica", 12, "bold")).pack(pady=(0, 15))

        ttk.Label(frame, text="Porta deste Nó (ex: 5001):", font=("Helvetica", 9, "bold")).pack(anchor="w")
        self.porta = ttk.Entry(frame, width=40)
        self.porta.insert(0, "5001")
        self.porta.pack(pady=(0, 10))

        ttk.Label(frame, text="Bootstrap IP:Porta (Deixe vazio se for o 1º):", font=("Helvetica", 9, "bold")).pack(anchor="w")
        self.bootstrap = ttk.Entry(frame, width=40)
        self.bootstrap.pack(pady=(0, 15))

        btn_frame = ttk.Frame(frame)
        btn_frame.pack(fill=tk.X)
        ttk.Button(btn_frame, text="Sair", command=self.cancelar).pack(side=tk.LEFT, padx=5)
        ttk.Button(btn_frame, text="Iniciar Nó", command=self.submit).pack(side=tk.RIGHT, padx=5)

    def submit(self):
        p = self.porta.get().strip()
        b = self.bootstrap.get().strip()
        if not p.isdigit():
            messagebox.showwarning("Erro", "A porta deve ser um número válido!", parent=self)
            return
        self.result = (int(p), b)
        self.destroy()

    def cancelar(self):
        self.result = None
        self.destroy()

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

        ttk.Label(frame, text="Endereço de Origem:", font=("Helvetica", 10, "bold")).pack(anchor="w")
        self.origem = ttk.Entry(frame, width=40)
        self.origem.insert(0, meu_endereco)
        self.origem.pack(pady=(0, 10))

        ttk.Label(frame, text="Endereço de Destino:", font=("Helvetica", 10, "bold")).pack(anchor="w")
        self.destino = ttk.Entry(frame, width=40)
        self.destino.insert(0, destino_padrao)
        self.destino.pack(pady=(0, 10))

        ttk.Label(frame, text="Valor a transferir:", font=("Helvetica", 10, "bold")).pack(anchor="w")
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
    def __init__(self, parent):
        super().__init__(parent)
        self.title("Consultar Outra Carteira")
        centralizar_janela(self, 350, 150)
        self.resizable(False, False)
        self.result = None
        self.transient(parent)
        self.grab_set()

        frame = ttk.Frame(self, padding=20)
        frame.pack(fill=tk.BOTH, expand=True)

        ttk.Label(frame, text="Endereço da Carteira a consultar:", font=("Helvetica", 10, "bold")).pack(anchor="w")
        self.endereco_var = tk.StringVar()
        ttk.Entry(frame, width=40, textvariable=self.endereco_var).pack(pady=(5, 15))

        btn_frame = ttk.Frame(frame)
        btn_frame.pack(fill=tk.X)
        ttk.Button(btn_frame, text="Cancelar", command=self.destroy).pack(side=tk.LEFT, padx=5)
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
        self.lendo_peers = False
        self.peers_temp = []
        self.process = None
        self.popup_saldo_ativo = False 

        self.root.withdraw()
        centralizar_janela(self.root, 1000, 680) 
        
        self.root.eval('tk::PlaceWindow . center')
        config_dlg = JanelaConfiguracao(self.root)
        self.root.wait_window(config_dlg)
        
        if not config_dlg.result:
            sys.exit() 
            
        porta, bootstrap = config_dlg.result
        self.meu_endereco = f"127.0.0.1:{porta}"
        
        self.root.deiconify()
        self.root.title(f"LSD Blockchain Node - [Porta {porta}]")
        self.root.configure(bg="#f4f4f4")
        
        style = ttk.Style()
        style.theme_use('clam')
        style.configure("TButton", font=("Helvetica", 10), padding=6)
        style.configure("Header.TLabel", font=("Helvetica", 12, "bold"), background="#e0e0e0", padding=5)
        style.configure("Treeview.Heading", font=("Helvetica", 10, "bold"))
        style.configure("Treeview", font=("Helvetica", 10), rowheight=25)

        self.status_bar = tk.Label(self.root, text=" 🔴 Inicializando...", bd=1, relief=tk.SUNKEN, anchor=tk.W, font=("Helvetica", 9), bg="#e0e0e0")
        self.status_bar.pack(side=tk.BOTTOM, fill=tk.X)

        left_panel = tk.Frame(self.root, width=280, bg="#e0e0e0", bd=1, relief=tk.SUNKEN)
        left_panel.pack(side=tk.LEFT, fill=tk.Y, padx=10, pady=(10, 5))
        left_panel.pack_propagate(False)

        self.saldo_frame = tk.Frame(left_panel, bg="#2ecc71", bd=2, relief=tk.GROOVE, cursor="hand2")
        self.saldo_frame.pack(fill=tk.X, padx=10, pady=10)
        self.saldo_frame.bind("<Button-1>", self.copiar_meu_endereco) 
        
        lbl_titulo_saldo = tk.Label(self.saldo_frame, text="O MEU SALDO", font=("Helvetica", 10, "bold"), bg="#2ecc71", fg="white")
        lbl_titulo_saldo.pack(pady=(5, 0))
        lbl_titulo_saldo.bind("<Button-1>", self.copiar_meu_endereco)
        
        self.lbl_saldo = tk.Label(self.saldo_frame, text="0.00", font=("Helvetica", 24, "bold"), bg="#2ecc71", fg="white")
        self.lbl_saldo.pack(pady=(0, 2))
        self.lbl_saldo.bind("<Button-1>", self.copiar_meu_endereco)
        
        lbl_dica = tk.Label(self.saldo_frame, text="(Clique para copiar endereço)", font=("Helvetica", 7), bg="#2ecc71", fg="#e8f8f5")
        lbl_dica.pack(pady=(0, 5))
        lbl_dica.bind("<Button-1>", self.copiar_meu_endereco)

        ttk.Label(left_panel, text="🛠️ Ações Rápidas", style="Header.TLabel", anchor="center").pack(fill=tk.X, pady=(10, 5))
        ttk.Button(left_panel, text="💸 Enviar Transação", command=self.action_transacao).pack(fill=tk.X, padx=15, pady=4)
        ttk.Button(left_panel, text="⛏️ Minerar Bloco", command=lambda: self.enviar_cmd("2\n")).pack(fill=tk.X, padx=15, pady=4)
        ttk.Button(left_panel, text="🔍 Consultar Outro Saldo", command=self.action_saldo_alheio).pack(fill=tk.X, padx=15, pady=4)
        ttk.Button(left_panel, text="🔄 Forçar Sincronização", command=lambda: self.enviar_cmd("6\n")).pack(fill=tk.X, padx=15, pady=4)
        
        ttk.Label(left_panel, text="🌐 Rede P2P Ativa", style="Header.TLabel", anchor="center").pack(fill=tk.X, pady=(20, 5))
        tk.Label(left_panel, text="(Duplo clique para transferir)", font=("Helvetica", 8, "italic"), bg="#e0e0e0", fg="#555").pack()
        
        self.lista_peers = tk.Listbox(left_panel, bg="#2c3e50", fg="white", font=("Consolas", 10), bd=0, highlightthickness=0)
        self.lista_peers.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        self.lista_peers.insert(tk.END, "A procurar peers...")
        self.lista_peers.bind('<Double-1>', self.on_peer_click)

        right_panel = tk.Frame(self.root, bg="#f4f4f4")
        right_panel.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True, padx=(0, 10), pady=(10, 5))

        ttk.Label(right_panel, text="📋 Histórico de Operações", font=("Helvetica", 12, "bold"), background="#f4f4f4").pack(anchor="w", pady=(0, 5))
        
        colunas = ("Hora", "Tipo", "Detalhes")
        self.tabela_ops = ttk.Treeview(right_panel, columns=colunas, show="headings", height=10)
        self.tabela_ops.heading("Hora", text="Hora")
        self.tabela_ops.heading("Tipo", text="Tipo")
        self.tabela_ops.heading("Detalhes", text="Detalhes")
        self.tabela_ops.column("Hora", width=80, anchor="center")
        self.tabela_ops.column("Tipo", width=150, anchor="center")
        self.tabela_ops.column("Detalhes", width=350, anchor="w")
        self.tabela_ops.pack(fill=tk.BOTH, expand=True)

        term_header = tk.Frame(right_panel, bg="#f4f4f4")
        term_header.pack(fill=tk.X, pady=(10, 2))
        ttk.Label(term_header, text="💻 Terminal Interno (Debug)", font=("Helvetica", 9, "bold"), background="#f4f4f4", foreground="gray").pack(side=tk.LEFT)
        ttk.Button(term_header, text="🗑️ Limpar", command=lambda: self.log_area.delete('1.0', tk.END)).pack(side=tk.RIGHT)

        self.log_area = scrolledtext.ScrolledText(right_panel, bg="#1e1e1e", fg="#555555", font=("Consolas", 9), wrap=tk.WORD, bd=0, height=8)
        self.log_area.pack(fill=tk.X)

        self.iniciar_cpp(porta, bootstrap)
        self.root.after(4000, self.auto_atualizar_peers)

    def iniciar_cpp(self, porta, bootstrap):
        # A lógica nativa para identificar o sistema operacional está correta.
        exe = "./build/Release/blockchain_node.exe" if os.name == 'nt' else "./build/blockchain_node"
        if not os.path.exists(exe):
            messagebox.showerror("Erro Fatal", f"Executável C++ não encontrado em:\n{exe}\n\nNo Linux, certifique-se de compilar com:\nmkdir build && cd build && cmake .. && make")
            sys.exit()

        cmd = [exe, "--port", str(porta)]
        if bootstrap: cmd.extend(["--bootstrap", bootstrap])

        # subprocess.Popen é totalmente multiplataforma. Funciona perfeitamente em Linux.
        self.process = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)
        threading.Thread(target=self.ler_stdout, daemon=True).start()

    def enviar_cmd(self, comando):
        if self.process and self.process.poll() is None:
            self.process.stdin.write(comando)
            self.process.stdin.flush()

    def ler_stdout(self):
        while self.process.poll() is None:
            linha = self.process.stdout.readline()
            if linha: self.root.after(0, self.processar_linha, linha)

    def atualizar_status(self, num_peers):
        if self.meu_endereco != "Desconhecido":
            texto = f" 🟢 Nó Ativo | Meu IP: {self.meu_endereco} | Peers na Rede: {num_peers}"
            self.status_bar.config(text=texto)

    def copiar_meu_endereco(self, event):
        if self.meu_endereco and self.meu_endereco != "Desconhecido":
            self.root.clipboard_clear()
            self.root.clipboard_append(self.meu_endereco)
            self.saldo_frame.config(bg="#27ae60")
            self.root.after(200, lambda: self.saldo_frame.config(bg="#2ecc71"))

    def registar_operacao(self, tipo, detalhes):
        hora = datetime.now().strftime("%H:%M:%S")
        self.tabela_ops.insert("", 0, values=(hora, tipo, detalhes))

    def pedir_atualizacao_saldo_silenciosa(self):
        self.enviar_cmd(f"4\n{self.meu_endereco}\n")

    def processar_linha(self, linha):
        texto = linha.strip()
        if not texto: return

        if "Transacao pendente criada" in texto or "Transacao criada" in texto:
            self.registar_operacao("Transação (Saída)", "Enviada para a rede.")
            self.pedir_atualizacao_saldo_silenciosa()
            
        elif "Nova transacao recebida" in texto:
            self.registar_operacao("Transação (Rede)", "Recebida de um peer.")
            self.pedir_atualizacao_saldo_silenciosa()

        elif "Bloco minerado" in texto or "Novo bloco adicionado" in texto:
            self.registar_operacao("Mineração", "Novo bloco consolidado na cadeia.")
            self.pedir_atualizacao_saldo_silenciosa()

        elif "foi invalidado!" in texto or "[Rejeitado]" in texto:
            self.registar_operacao("Falha na Rede", "Bloco rejeitado (Índice duplicado/Órfão).")

        elif "Cadeia substituida" in texto:
            self.registar_operacao("Consenso", "Blockchain sincronizada com a rede.")
            self.pedir_atualizacao_saldo_silenciosa()

        if "Saldo de" in texto:
            valor = texto.split(":")[-1].strip() 
            if self.popup_saldo_ativo:
                messagebox.showinfo("Consulta de Carteira", texto)
                self.popup_saldo_ativo = False
            else:
                self.lbl_saldo.config(text=f"{valor}")
            return 

        if "Iniciando Blockchain" in texto:
            match = re.search(r'([\d\.]+:\d+)', texto)
            if match:
                self.meu_endereco = match.group(1)
                self.atualizar_status(0)
                self.pedir_atualizacao_saldo_silenciosa()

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

        lixo = [
            "Menu de Comandos", "1. Criar transacao", "2. Minerar bloco", 
            "3. Ver blockchain", "4. Ver saldo", "5. Ver peers", 
            "6. Sincronizar", "0. Sair", "Escolha:", "=========================",
            "Digite o endereco", "Origem:", "Destino:", "Valor:"
        ]
        
        if not any(item in texto for item in lixo):
            self.log_area.insert(tk.END, linha)
            self.log_area.see(tk.END)

    def auto_atualizar_peers(self):
        self.enviar_cmd("5\n")
        self.root.after(4000, self.auto_atualizar_peers)

    def atualizar_ui_peers(self):
        self.lista_peers.delete(0, tk.END)
        num_peers = len(self.peers_temp)
        
        self.atualizar_status(num_peers)
        
        if not self.peers_temp:
            self.lista_peers.insert(tk.END, " Sem conexões ativas.")
        else:
            for p in self.peers_temp:
                self.lista_peers.insert(tk.END, f" 🟢 {p}")

    def action_transacao(self, destino_padrao=""):
        dlg = JanelaTransacao(self.root, self.meu_endereco, destino_padrao)
        self.root.wait_window(dlg)
        if dlg.result:
            o, d, v = dlg.result
            self.enviar_cmd(f"1\n{o}\n{d}\n{v}\n")

    def action_saldo_alheio(self):
        dlg = JanelaSaldo(self.root)
        self.root.wait_window(dlg)
        if dlg.result:
            self.popup_saldo_ativo = True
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
        # Terminate enviará um SIGTERM no Linux (o que é correto para fechar graciosamente)
        if self.process:
            self.process.terminate()
        self.root.destroy()

if __name__ == "__main__":
    root = tk.Tk()
    app = BlockchainGUI(root)
    root.protocol("WM_DELETE_WINDOW", app.fechar)
    root.mainloop()