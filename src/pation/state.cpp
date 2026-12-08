#include "pdf/xref.h"
#include "pation/document.h"
#include "pation/state.h"
#include "pdf/parser.h"
#include "pdf/page.h"
#include "pdf/stream.h"
#include "pdf/writer.h"
#include <new>
#include <stdio.h>
#include <stdlib.h>

void drop_state (pt_state *st){
    // state 
    if (st == NULL) return;

    // doc
    if (st->doc != NULL){
        delete st->doc;
    }
    // xref
    if (st->xref != NULL){
        delete st->xref;
    }
    if (st->page != NULL){
        delete st->page;
    }
    if (st->parser != NULL) {
        delete st->parser;
    }
    if (st->stream != NULL){
        delete st->stream;
    }
    if (st->writer != NULL){
        delete st->writer;
    }

    delete st;
}


pt_state *pt_init_state(pt_context *ctx){
    pt_state *st = new (std::nothrow) pt_state{};
    if (st == NULL){
        return NULL;
    }
    try {
        st->doc = new (std::nothrow) pt_document{};
        if (st->doc == NULL){
            drop_state(st);
            return NULL;
        }
        st->xref  = new (std::nothrow) pdf_xref{};
        if (st->xref == NULL){
            drop_state(st);
            return NULL;
        }
        st->page = new (std::nothrow) pdf_page{};
        if (st->page == NULL){
            drop_state(st);
            return NULL;
        }
        st->parser = new (std::nothrow) pdf_parser{};
        if (st->parser == NULL){
            drop_state(st);
            return NULL;
        }
        st->stream = new (std::nothrow) pdf_stream{};
        if (st->stream == NULL){
            drop_state(st);
            return NULL;
        }
        st->writer = new (std::nothrow) pdf_writer{};
        if (st->writer == NULL){
            drop_state(st);
            return NULL;
        }
        main_doc(ctx, st);
        main_xref(st);
        main_page(ctx, st);
        main_parser(ctx, st);
        main_stream(ctx, st);
        main_writer(st);
        st->free = drop_state;
        return st;
    } catch (...) {
        drop_state(st);
        return NULL;
    }
}
