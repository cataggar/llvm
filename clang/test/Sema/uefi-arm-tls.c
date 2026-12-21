// RUN: %clang_cc1 -triple thumbv7-unknown-uefi -fms-extensions -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple armv7-unknown-uefi -fms-extensions -fsyntax-only -verify %s

_Thread_local int t1; // expected-error {{thread-local storage is not supported for the current target}}
__thread int t2;      // expected-error {{thread-local storage is not supported for the current target}}
__declspec(thread) int t3; // expected-error {{thread-local storage is not supported for the current target}}
