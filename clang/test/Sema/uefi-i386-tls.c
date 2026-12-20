// RUN: %clang_cc1 -triple i386-unknown-uefi -fms-extensions -fsyntax-only -verify %s

_Thread_local int a;        // expected-error {{thread-local storage is not supported for the current target}}
__thread int b;             // expected-error {{thread-local storage is not supported for the current target}}
__declspec(thread) int c;   // expected-error {{thread-local storage is not supported for the current target}}
