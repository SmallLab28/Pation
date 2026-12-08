#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#endif
#include <iostream>
#include <vector>
#include <string>
#include "pdf/xref.h"
#include "pation/document.h"
#include "pdf/page.h"
#include "pdf/xref.h"
#include "pdf/parser.h"
#include "pation/context.h"
#include "pation/file_utils.h"
#include "pdf/stream.h"
#include "pdf/writer.h"
using namespace std;

pt_state* pt_load_pdf(pt_context *ctx, const char *filepath) {
    if (!ctx || !ctx->file || !filepath) return NULL;
    ctx->file->file_name = filepath;
    
    pt_state *st = pt_init_state(ctx);
    if (!st) return NULL; 

    try {
        if (!st->doc->check_magic_byte(ctx, st)) {
            st->free(st);
            return NULL;
        }
        if (st->xref) {
            st->xref->find(ctx, st);
            int e = st->xref->dictionary(ctx, st);
            if (e == PT_DOC_TABLE) {
                printf("XREF dictionary built successfully!\n");
            }
            else if (e == PT_DOC_STREAM){
                printf("XREF dictionary built successfully\n");
            }
            else {
                printf("XREF dictionary failed!\n");
                st->free(st);
                return NULL;
            }
            st->xref->trailer(ctx, st);
        } else {
            st->free(st);
            return NULL;
        }
    } catch (...) {
        st->free(st);
        return NULL;
    }
    return st; 
} 


int main (int argc, char **argv) {
#ifdef _WIN32
    int w_argc = 0;
    wchar_t **w_argv = CommandLineToArgvW(GetCommandLineW(), &w_argc);
    std::vector<std::string> utf8_args;
    std::vector<char*> utf8_argv;
    if (w_argv && w_argc > 0) {
        utf8_args.resize(w_argc);
        utf8_argv.resize(w_argc);
        for (int i = 0; i < w_argc; i++) {
            int len = WideCharToMultiByte(CP_UTF8, 0, w_argv[i], -1, NULL, 0, NULL, NULL);
            if (len > 0) {
                std::vector<char> converted((size_t)len);
                if (WideCharToMultiByte(CP_UTF8, 0, w_argv[i], -1, converted.data(), len, NULL, NULL) > 0) {
                    utf8_args[i].assign(converted.data(), (size_t)len - 1);
                }
            }
            utf8_argv[i] = utf8_args[i].data();
        }
        argc = w_argc;
        argv = utf8_argv.data();
        LocalFree(w_argv);
    }
#endif

    if (argc < 3) {
        std::cout << "Usage: pation <input.pdf> <output.pdf> [target_dpi (default 150)]\n";
        return 1;
    }

    const char *filepath = argv[1];
    const char *outpath = argv[2];
    int target_dpi = 150;
    int target_quality = 25;
    bool traditional_xref = false;

    if (argc >= 4) {
        target_dpi = std::atoi(argv[3]);
        if (target_dpi <= 0) target_dpi = 150;
    }
    if (argc >= 5) {
        target_quality = std::atoi(argv[4]);
        if (target_quality <= 0) target_quality = 25;
    }
    if (argc >= 6) {
        std::string arg = argv[5];
        if (arg == "1" || arg == "true" || arg == "traditional") {
            traditional_xref = true;
        }
    }

    pt_context *ctx = pt_ctx_create();
    pt_state *st = NULL;
    int res = -1;
    try {
        if (!ctx) throw std::bad_alloc();
        st = pt_load_pdf(ctx, filepath);
        if (!st) {
            std::cout << "Failed to load PDF state. Preserving original file if possible.\n";
        } else {
            if (st->page && (ctx->doc == PT_DOC_TABLE || ctx->doc == PT_DOC_STREAM)) {
                st->page->page_root(ctx, st);
            }
            if (st->writer) {
                st->writer->target_dpi = target_dpi;
                st->writer->target_quality = target_quality;
                st->writer->traditional_xref = traditional_xref;
                printf("Optimising and rewriting PDF to %s with %d DPI, %d Quality...\n", outpath, target_dpi, target_quality);
                res = st->writer->rewrite(ctx, st, outpath);
                if (res == 0) printf("PDF rewritten successfully! Check %s\n", outpath);
                else printf("Compression failed; the original will be copied to the output.\n");
            }
        }
    } catch (const std::exception &e) {
        printf("Compression error: %s\n", e.what());
        res = -1;
    } catch (...) {
        printf("Compression error.\n");
        res = -1;
    }

    if (st) st->free(st);
    if (ctx) ctx->free(ctx);
    if (res == 0) return 0;
    if (pt_copy_file_utf8(filepath, outpath)) {
        printf("Original PDF copied to %s.\n", outpath);
        return 0;
    }
    printf("Failed to preserve the original PDF at %s.\n", outpath);
    return 1;
}
