param([int]$Port = 8080, [switch]$NoOpen)

$root = Split-Path -Parent $MyInvocation.MyCommand.Path

Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Threading;

public static class FastStaticServer {
    static readonly Dictionary<string, string> Mime = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase) {
        { ".html",       "text/html; charset=utf-8" },
        { ".js",         "application/javascript; charset=utf-8" },
        { ".wasm",       "application/wasm" },
        { ".png",        "image/png" },
        { ".mp3",        "audio/mpeg" },
        { ".wav",        "audio/wav" },
        { ".txt",        "text/plain; charset=utf-8" },
        { ".ini",        "text/plain; charset=utf-8" },
        { ".spritefont", "application/xml; charset=utf-8" },
        { ".css",        "text/css; charset=utf-8" },
        { ".ico",        "image/x-icon" }
    };

    public static void Run(string rootDir, int port) {
        var listener = new HttpListener();
        listener.Prefixes.Add("http://127.0.0.1:" + port + "/");
        listener.Start();
        try {
            while (listener.IsListening) {
                var ctx = listener.GetContext();
                ThreadPool.QueueUserWorkItem(_ => Handle(ctx, rootDir));
            }
        } finally {
            listener.Stop();
        }
    }

    static void Handle(HttpListenerContext ctx, string rootDir) {
        try {
            string reqPath = Uri.UnescapeDataString(ctx.Request.Url.AbsolutePath.TrimStart('/'));
            if (string.IsNullOrEmpty(reqPath)) reqPath = "index.html";
            string fullPath = Path.GetFullPath(Path.Combine(rootDir, reqPath.Replace('/', Path.DirectorySeparatorChar)));
            if (fullPath.StartsWith(rootDir, StringComparison.OrdinalIgnoreCase) && File.Exists(fullPath)) {
                string ext = Path.GetExtension(fullPath);
                string mime;
                ctx.Response.ContentType = Mime.TryGetValue(ext, out mime) ? mime : "application/octet-stream";
                ctx.Response.Headers["Cache-Control"] = "no-cache";
                ctx.Response.Headers["Accept-Ranges"] = "bytes";
                byte[] bytes = File.ReadAllBytes(fullPath);
                string range = ctx.Request.Headers["Range"];
                if (!string.IsNullOrEmpty(range) && range.StartsWith("bytes=")) {
                    string[] parts = range.Substring(6).Split('-');
                    long start = 0;
                    long.TryParse(parts[0], out start);
                    long end = bytes.Length - 1;
                    if (parts.Length > 1 && !string.IsNullOrEmpty(parts[1])) long.TryParse(parts[1], out end);
                    if (end >= bytes.Length) end = bytes.Length - 1;
                    if (start > end) start = 0;
                    int count = (int)(end - start + 1);
                    ctx.Response.StatusCode = 206;
                    ctx.Response.Headers["Content-Range"] = string.Format("bytes {0}-{1}/{2}", start, end, bytes.Length);
                    ctx.Response.ContentLength64 = count;
                    ctx.Response.OutputStream.Write(bytes, (int)start, count);
                } else {
                    ctx.Response.ContentLength64 = bytes.Length;
                    ctx.Response.OutputStream.Write(bytes, 0, bytes.Length);
                }
            } else {
                ctx.Response.StatusCode = 404;
            }
        } catch {
            try { ctx.Response.StatusCode = 500; } catch {}
        } finally {
            try { ctx.Response.OutputStream.Close(); } catch {}
        }
    }
}
"@

$prefix = "http://127.0.0.1:$Port/"
Write-Host "LOGO Remastered fast server running at $prefix (Press Ctrl+C to stop)"
if (-not $NoOpen) { Start-Process $prefix }
[FastStaticServer]::Run($root, $Port)
