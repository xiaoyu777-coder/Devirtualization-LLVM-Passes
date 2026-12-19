source_filename = "lifted_code"
target datalayout = "e-m:w-i64:64-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-windows-msvc-coff"

; Function Attrs: nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none)
declare i8 @llvm.ctpop.i8(i8) #0

define i64 @xor_eax_eax(i64 %in_state_2216, i64 %in_state_2472, i64 %initial_pc, i8 %undefined_8_0) {
state.adapter:
  ret i64 0
}

define { i8, i8, i8, i8, i8, i8, i64, i64 } @xor_eax_eax_delta(i64 %in_state_2216, i64 %in_state_2472, i64 %initial_pc, i8 %undefined_8_0) {
state.adapter:
  %0 = add i64 %initial_pc, 2
  %1 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } { i8 0, i8 1, i8 poison, i8 poison, i8 poison, i8 poison, i64 poison, i64 poison }, i8 %undefined_8_0, 2
  %2 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %1, i8 1, 3
  %3 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %2, i8 0, 4
  %4 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %3, i8 0, 5
  %5 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %4, i64 0, 6
  %6 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %5, i64 %0, 7
  ret { i8, i8, i8, i8, i8, i8, i64, i64 } %6
}

attributes #0 = { nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none) }
