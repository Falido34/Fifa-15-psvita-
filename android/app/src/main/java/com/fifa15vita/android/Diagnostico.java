package com.fifa15vita.android;

import android.content.ContentValues;
import android.content.Context;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.MediaStore;
import android.widget.Toast;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.OutputStream;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

final class Diagnostico {
    private Diagnostico() {}

    static void registrar(Context c, String mensagem) {
        String linha = new java.text.SimpleDateFormat("yyyy-MM-dd HH:mm:ss.SSS", Locale.US).format(new Date()) + " | " + mensagem + "\n";
        try {
            File interno = new File(c.getFilesDir(), "diagnosticos/fifa15vita-android.log");
            File pai = interno.getParentFile(); if (pai != null) pai.mkdirs();
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(interno, true)) { out.write(linha.getBytes(StandardCharsets.UTF_8)); out.getFD().sync(); }
        } catch (Exception ignored) {}
        try {
            File externo = new File(new File(Pastas.raiz(), "logs"), "fifa15vita-android.log");
            File pai = externo.getParentFile(); if (pai != null) pai.mkdirs();
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(externo, true)) { out.write(linha.getBytes(StandardCharsets.UTF_8)); out.getFD().sync(); }
        } catch (Exception ignored) {}
        android.util.Log.i("FIFA15Vita", mensagem);
    }

    static void registrarErro(Context c, String titulo, Throwable erro) {
        StringWriter sw = new StringWriter();
        erro.printStackTrace(new PrintWriter(sw));
        registrar(c, titulo + "\n" + sw);
    }

    static void salvar(Context c) {
        String stamp = new SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(new Date());
        String nome = "FIFA15Vita-diagnostico-" + stamp + ".txt";
        try {
            byte[] relatorio = gerar(c);
            if (Build.VERSION.SDK_INT >= 29) {
                ContentValues v = new ContentValues();
                v.put(MediaStore.MediaColumns.DISPLAY_NAME, nome);
                v.put(MediaStore.MediaColumns.MIME_TYPE, "text/plain");
                v.put(MediaStore.MediaColumns.RELATIVE_PATH, Environment.DIRECTORY_DOWNLOADS + "/FIFA15Vita-Logs/");
                v.put(MediaStore.MediaColumns.IS_PENDING, 1);
                Uri uri = c.getContentResolver().insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, v);
                if (uri == null) throw new IllegalStateException("Não foi possível criar o arquivo em Downloads");
                try (OutputStream out = c.getContentResolver().openOutputStream(uri)) {
                    if (out == null) throw new IllegalStateException("Não foi possível gravar o relatório");
                    out.write(relatorio);
                }
                ContentValues pronto = new ContentValues();
                pronto.put(MediaStore.MediaColumns.IS_PENDING, 0);
                c.getContentResolver().update(uri, pronto, null, null);
            } else {
                File pasta = new File(Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS), "FIFA15Vita-Logs");
                if (!pasta.exists() && !pasta.mkdirs()) throw new IllegalStateException("Não consegui criar a pasta de logs");
                try (OutputStream out = new java.io.FileOutputStream(new File(pasta, nome))) { out.write(relatorio); }
            }
            Toast.makeText(c, "Diagnóstico salvo em Downloads/FIFA15Vita-Logs/" + nome, Toast.LENGTH_LONG).show();
        } catch (Exception e) {
            Toast.makeText(c, "Falha ao salvar diagnóstico: " + e.getMessage(), Toast.LENGTH_LONG).show();
        }
    }

    private static byte[] gerar(Context c) throws Exception {
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        StringBuilder s = new StringBuilder(4096);
        s.append("FIFA 15 Vita Android — DIAGNÓSTICO COMPLETO\n")
         .append("Gerado: ").append(new Date()).append('\n')
         .append("Pacote: ").append(c.getPackageName()).append('\n')
         .append("Versão: ");
        try {
            android.content.pm.PackageInfo p = c.getPackageManager().getPackageInfo(c.getPackageName(), 0);
            s.append(p.versionName).append(" (code ").append(p.versionCode).append(')');
        } catch (Exception e) { s.append("indisponível: ").append(e); }
        s.append('\n').append("Fabricante: ").append(Build.MANUFACTURER)
         .append("\nModelo: ").append(Build.MODEL)
         .append("\nDispositivo: ").append(Build.DEVICE)
         .append("\nAndroid: ").append(Build.VERSION.RELEASE)
         .append(" (SDK ").append(Build.VERSION.SDK_INT).append(')')
         .append("\nABI: ").append(java.util.Arrays.toString(Build.SUPPORTED_ABIS))
         .append("\nPasta do jogo: ").append(Pastas.raiz().getAbsolutePath())
         .append("\nPasta válida: ").append(Pastas.faltando(Pastas.raiz()) == null)
         .append("\nPasta dos relatórios: Download/FIFA15Vita-Logs/")
         .append("\n\n========== ARQUIVOS DE LOG DO JOGO ==========\n");
        if (Build.VERSION.SDK_INT >= 30) {
            s.append("\n========== SAÍDAS RECENTES DO APP ==========\n");
            try {
                android.app.ActivityManager am = c.getSystemService(android.app.ActivityManager.class);
                if (am != null) {
                    for (android.app.ApplicationExitInfo exit : am.getHistoricalProcessExitReasons(c.getPackageName(), 0, 8)) {
                        s.append(new Date(exit.getTimestamp())).append(" processo=").append(exit.getProcessName())
                         .append(" motivo=").append(exit.getReason()).append(" status=").append(exit.getStatus())
                         .append(" descrição=").append(exit.getDescription()).append('\n');
                    }
                }
            } catch (Exception e) { s.append("Indisponível: ").append(e).append('\n'); }
        }
        b.write(s.toString().getBytes(StandardCharsets.UTF_8));
        File raiz = Pastas.raiz();
        copiarTexto(new File(raiz, "logs"), b);
        b.write("\n========== LOGS INTERNOS DO APP ==========\n".getBytes(StandardCharsets.UTF_8));
        copiarTexto(new File(c.getFilesDir(), "diagnosticos"), b);
        File env = new File(raiz, "vitart_env.txt");
        if (env.isFile()) copiarArquivo(env, b);
        b.write("\n========== LOGCAT COMPLETO DO ANDROID ==========\n".getBytes(StandardCharsets.UTF_8));
        b.write(("\n========== LOGCAT FILTRADO FIFA/VITART ==========\n").getBytes(StandardCharsets.UTF_8));
        Process proc = null;
        try {
            proc = new ProcessBuilder("logcat", "-b", "all", "-d", "-v", "threadtime").redirectErrorStream(true).start();
            try (java.io.InputStream in = proc.getInputStream()) {
                byte[] buf = new byte[32768]; int n;
                while ((n = in.read(buf)) != -1) b.write(buf, 0, n);
            }
            int code = proc.waitFor();
            if (code != 0) b.write(("\n[logcat terminou com código " + code + "]\n").getBytes(StandardCharsets.UTF_8));
        } catch (Exception e) {
            b.write(("\n[Não foi possível ler logcat: " + e + "]\n").getBytes(StandardCharsets.UTF_8));
            if (proc != null) proc.destroy();
        }
        return b.toByteArray();
    }

    private static void copiarTexto(File dir, ByteArrayOutputStream out) throws Exception {
        if (!dir.isDirectory()) {
            out.write(("[Pasta de logs ainda não existe: " + dir + "]\n").getBytes(StandardCharsets.UTF_8));
            return;
        }
        File[] fs = dir.listFiles();
        if (fs == null) return;
        java.util.Arrays.sort(fs, (a, b) -> a.getName().compareToIgnoreCase(b.getName()));
        for (File f : fs) {
            if (f.isDirectory()) copiarTexto(f, out);
            else if (f.isFile() && (f.getName().endsWith(".log") || f.getName().endsWith(".txt") || f.getName().endsWith(".json"))) copiarArquivo(f, out);
        }
    }

    private static void copiarArquivo(File f, ByteArrayOutputStream out) throws Exception {
        out.write(("\n\n----- INÍCIO: " + f.getAbsolutePath() + " (" + f.length() + " bytes) -----\n").getBytes(StandardCharsets.UTF_8));
        try (FileInputStream in = new FileInputStream(f)) {
            byte[] buf = new byte[32768]; int n;
            while ((n = in.read(buf)) != -1) out.write(buf, 0, n);
        }
        out.write(("\n----- FIM: " + f.getName() + " -----\n").getBytes(StandardCharsets.UTF_8));
    }
}