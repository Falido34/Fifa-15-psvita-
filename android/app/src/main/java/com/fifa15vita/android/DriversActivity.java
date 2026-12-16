package com.fifa15vita.android;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;

public final class DriversActivity extends Activity {
    private static final int PICK_DRIVER = 4201;
    private LinearLayout root;
    private TextView status;
    private TextView info;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        ScrollView scroll = new ScrollView(this);
        root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(24, 20, 24, 24);
        root.setBackgroundColor(0xff101820);
        scroll.addView(root);
        TextView title = new TextView(this);
        title.setText("Adreno Tools — drivers Vulkan");
        title.setTextColor(0xffffffff);
        title.setTextSize(23);
        title.setGravity(Gravity.CENTER);
        root.addView(title);
        info = new TextView(this);
        info.setTextColor(0xffd7e2ee);
        info.setTextSize(15);
        info.setPadding(0, 18, 0, 18);
        root.addView(info);
        status = new TextView(this);
        status.setTextColor(0xff80cbc4);
        status.setTextSize(14);
        status.setPadding(0, 4, 0, 12);
        root.addView(status);
        botao("Baixar driver recomendado para minha GPU", this::baixarRecomendado);
        botao("Importar pacote AdrenoTools (.zip)", this::selecionarArquivo);
        botao("Selecionar driver instalado", this::selecionarDriver);
        botao("Usar driver original do celular", () -> {
            Drivers.escolherManual(this, Drivers.SISTEMA);
            atualizar();
            Toast.makeText(this, "Driver original selecionado. Reinicie o jogo.", Toast.LENGTH_LONG).show();
        });
        botao("Remover driver importado", this::removerDriver);
        botao("Voltar", this::finish);
        setContentView(scroll);
        atualizar();
    }

    private void botao(String texto, Runnable acao) {
        Button b = new Button(this);
        b.setText(texto);
        b.setAllCaps(false);
        b.setOnClickListener(v -> acao.run());
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, -2);
        p.topMargin = 7;
        root.addView(b, p);
    }

    private void atualizar() {
        GpuInfo g = GpuInfo.detectar(this);
        String id = Drivers.escolher(this);
        String ativo = id == null ? Drivers.SISTEMA : id;
        String modo = Drivers.modo(this).equals(Drivers.MODO_AUTO) ? "Automático" : "Manual";
        StringBuilder s = new StringBuilder();
        s.append("GPU detectada: ").append(g.nome).append("\n");
        s.append("Família: ").append(g.familia.rotulo).append("\n");
        s.append("Modo: ").append(modo).append("\n");
        s.append("Driver selecionado: ").append(Drivers.rotulo(this, ativo)).append("\n");
        s.append("Aplicação: no próximo início do FIFA 15");
        info.setText(s.toString());
        status.setText("Pacotes instalados: " + Drivers.importados(this).size()
                + "  |  AdrenoTools nativo: integrado");
    }

    private void baixarRecomendado() {
        Drivers.voltarAoAutomatico(this);
        status.setText("Consultando repositórios e verificando o driver compatível…");
        new Thread(() -> Drivers.automatico(this, true, texto -> runOnUiThread(() -> {
            status.setText(texto);
            atualizar();
            status.setText(texto);
        })), "adrenotools-auto").start();
    }

    private void selecionarArquivo() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.putExtra(Intent.EXTRA_MIME_TYPES, new String[]{"application/zip", "application/x-zip-compressed", "application/octet-stream"});
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        startActivityForResult(i, PICK_DRIVER);
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK_DRIVER || result != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        status.setText("Validando e instalando pacote…");
        new Thread(() -> {
            try (InputStream in = getContentResolver().openInputStream(uri)) {
                if (in == null) throw new Exception("Não foi possível abrir o arquivo");
                String id = Drivers.instalarZip(this, in, null);
                Drivers.escolherManual(this, id);
                runOnUiThread(() -> {
                    atualizar();
                    status.setText("Driver instalado e selecionado: " + Drivers.rotulo(this, id)
                            + ". Feche e abra o jogo para aplicar.");
                    Toast.makeText(this, "AdrenoTools instalado", Toast.LENGTH_LONG).show();
                });
            } catch (Exception e) {
                runOnUiThread(() -> status.setText("Falha ao importar: " + e.getMessage()));
            }
        }, "adrenotools-import").start();
    }

    private void selecionarDriver() {
        List<String> ids = new ArrayList<>();
        ids.add(Drivers.SISTEMA);
        for (String id : Drivers.EMBUTIDOS) if (Drivers.temEmbutido(this, id)) ids.add(id);
        ids.addAll(Drivers.importados(this));
        String[] nomes = new String[ids.size()];
        for (int i = 0; i < ids.size(); i++) nomes[i] = Drivers.rotulo(this, ids.get(i));
        new AlertDialog.Builder(this).setTitle("Escolher driver Vulkan")
                .setItems(nomes, (d, which) -> {
                    String id = ids.get(which);
                    Drivers.escolherManual(this, id);
                    atualizar();
                    Toast.makeText(this, "Driver selecionado. Reinicie o FIFA 15.", Toast.LENGTH_LONG).show();
                }).setNegativeButton("Cancelar", null).show();
    }

    private void removerDriver() {
        List<String> ids = Drivers.importados(this);
        if (ids.isEmpty()) {
            Toast.makeText(this, "Nenhum pacote importado para remover.", Toast.LENGTH_SHORT).show();
            return;
        }
        String[] nomes = new String[ids.size()];
        for (int i = 0; i < ids.size(); i++) nomes[i] = Drivers.rotulo(this, ids.get(i));
        new AlertDialog.Builder(this).setTitle("Remover pacote")
                .setItems(nomes, (d, which) -> {
                    Drivers.remover(this, ids.get(which));
                    atualizar();
                    Toast.makeText(this, "Pacote removido.", Toast.LENGTH_SHORT).show();
                }).setNegativeButton("Cancelar", null).show();
    }
}