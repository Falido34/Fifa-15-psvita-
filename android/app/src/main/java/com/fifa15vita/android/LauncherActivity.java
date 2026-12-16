package com.fifa15vita.android;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.ScrollView;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.content.res.ColorStateList;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

public final class LauncherActivity extends Activity {
    static final String EXTRA_SEM_ABERTURA = "sem_abertura";
    private static final int PICK_GAME = 4101;
    private TextView status;
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        Pastas.carregar(this);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setPadding(dp(20), dp(12), dp(20), dp(12));
        root.setBackgroundColor(0xff101820);
        TextView title = new TextView(this);
        title.setText("FIFA 15 Vita — Android"); title.setTextColor(0xffffffff); title.setTextSize(26);
        title.setGravity(Gravity.CENTER); root.addView(title);
        title.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        adicionarTikTok(root);
        TextView info = new TextView(this);
        info.setText("Selecione a pasta PCSE00481 extraída do seu PKG. Ela deve conter sce_sys, eboot.bin e data.");
        info.setTextColor(0xffcbd5e1); info.setTextSize(16); info.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams ip = new LinearLayout.LayoutParams(-1, -2); ip.topMargin = 18; root.addView(info, ip);
        status = new TextView(this); status.setTextColor(0xff93c5fd); status.setTextSize(14); status.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams sp = new LinearLayout.LayoutParams(-1, -2); sp.topMargin = 20; root.addView(status, sp);
        Button choose = new Button(this); choose.setText("Selecionar pasta PCSE00481");
        choose.setOnClickListener(v -> escolher());
        LinearLayout.LayoutParams bp = new LinearLayout.LayoutParams(-1, -2); bp.topMargin = 22; root.addView(choose, bp);
        Button play = new Button(this); play.setText("Iniciar FIFA 15"); play.setOnClickListener(v -> iniciar());
        LinearLayout.LayoutParams pp = new LinearLayout.LayoutParams(-1, -2); pp.topMargin = 10; root.addView(play, pp);
        Button drivers = new Button(this);
        drivers.setText("Adreno Tools — drivers gráficos");
        drivers.setOnClickListener(v -> startActivity(new Intent(this, DriversActivity.class)));
        LinearLayout.LayoutParams gp = new LinearLayout.LayoutParams(-1, -2); gp.topMargin = 10; root.addView(drivers, gp);
        Button diagnostico = new Button(this);
        diagnostico.setText("Diagnóstico completo — salvar em FIFA15Vita-Logs");
        diagnostico.setOnClickListener(v -> Diagnostico.salvar(this));
        LinearLayout.LayoutParams dp = new LinearLayout.LayoutParams(-1, -2); dp.topMargin = 10; root.addView(diagnostico, dp);
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setBackgroundColor(0xff101820);
        scroll.addView(root, new ScrollView.LayoutParams(-1, -2));
        setContentView(scroll); atualizar();
    }
    private int dp(float value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private void adicionarTikTok(LinearLayout root) {
        LinearLayout card = new LinearLayout(this);
        card.setOrientation(LinearLayout.HORIZONTAL);
        card.setGravity(Gravity.CENTER_VERTICAL);
        card.setPadding(dp(14), dp(10), dp(14), dp(10));
        GradientDrawable glass = new GradientDrawable(
                GradientDrawable.Orientation.TL_BR, new int[]{0xff22333f, 0xff161c29});
        glass.setCornerRadius(dp(20));
        glass.setStroke(dp(1), 0x5576dfe4);
        card.setBackground(new RippleDrawable(ColorStateList.valueOf(0x33ffffff), glass, null));
        ImageView logo = new ImageView(this);
        logo.setImageResource(R.drawable.ic_tiktok_social);
        logo.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        card.addView(logo, new LinearLayout.LayoutParams(dp(38), dp(38)));
        LinearLayout copy = new LinearLayout(this);
        copy.setOrientation(LinearLayout.VERTICAL);
        copy.setPadding(dp(13), 0, dp(8), 0);
        TextView heading = new TextView(this);
        heading.setText("ACOMPANHE O PROJETO NO TIKTOK");
        heading.setTextColor(0xffa8dce2);
        heading.setTextSize(10);
        heading.setLetterSpacing(0.09f);
        heading.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        copy.addView(heading);
        TextView profile = new TextView(this);
        profile.setText("@gojoufalido");
        profile.setTextColor(0xfff5f8ff);
        profile.setTextSize(21);
        profile.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        copy.addView(profile);
        TextView hint = new TextView(this);
        hint.setText("Novidades, atualizações e muito futebol.");
        hint.setTextColor(0xffb7c4d2);
        hint.setTextSize(12);
        copy.addView(hint);
        card.addView(copy, new LinearLayout.LayoutParams(0, -2, 1));
        TextView arrow = new TextView(this);
        arrow.setText("↗");
        arrow.setTextColor(0xfff5f8ff);
        arrow.setTextSize(24);
        card.addView(arrow);
        card.setContentDescription("Acompanhe o projeto no TikTok, @gojoufalido");
        card.setFocusable(true);
        card.setOnClickListener(v -> {
            Intent link = new Intent(Intent.ACTION_VIEW, Uri.parse(
                    "https://www.tiktok.com/@gojoufalido?_r=1&_t=ZS-9C8c3TPoEvE"));
            try {
                startActivity(link);
            } catch (android.content.ActivityNotFoundException e) {
                Toast.makeText(this, "Nenhum navegador disponível para abrir o TikTok.", Toast.LENGTH_LONG).show();
            }
        });
        LinearLayout.LayoutParams cp = new LinearLayout.LayoutParams(-1, -2);
        cp.topMargin = dp(12);
        root.addView(card, cp);
    }
    private void escolher() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        startActivityForResult(i, PICK_GAME);
    }
    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK_GAME || result != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        try { getContentResolver().takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION); } catch (Exception ignored) {}
        try {
            String doc = DocumentsContract.getTreeDocumentId(uri);
            String path = Pastas.caminhoDaArvore(doc);
            Pastas.guardar(this, path); atualizar();
        } catch (Exception e) { Toast.makeText(this, "Não consegui ler a pasta selecionada", Toast.LENGTH_LONG).show(); }
    }
    private void atualizar() {
        java.io.File f = Pastas.raiz();
        String falta = Pastas.faltando(f);
        status.setText(falta == null ? "Pasta pronta: " + f.getAbsolutePath() : "Pasta atual: " + f.getAbsolutePath() + "\nFalta: " + falta);
    }
    private void iniciar() {
        java.io.File f = Pastas.raiz(); String falta = Pastas.faltando(f);
        if (falta != null) { Toast.makeText(this, "Selecione a pasta extraída PCSE00481. Falta: " + falta, Toast.LENGTH_LONG).show(); return; }
        Diagnostico.registrar(this, "Launcher: usuário solicitou iniciar FIFA 15; pasta=" + f.getAbsolutePath());
        startActivity(new Intent(this, GameActivity.class));
    }
}