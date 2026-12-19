source_filename = "lifted_code"
target datalayout = "e-m:w-i64:64-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-windows-msvc-coff"

; Function Attrs: nounwind
define ptr @sub_1000(ptr noalias initializes((2065, 2066), (2067, 2068), (2069, 2070), (2071, 2072), (2073, 2074), (2077, 2078), (2472, 2480)) %state, i64 %program_counter, ptr noalias %memory) local_unnamed_addr #0 {
  %EAX = getelementptr inbounds nuw i8, ptr %state, i64 2216
  %PC = getelementptr inbounds nuw i8, ptr %state, i64 2472
  %1 = add i64 %program_counter, 2
  %2 = load i64, ptr %EAX, align 8
  %3 = trunc i64 %2 to i32
  store i64 0, ptr %EAX, align 8
  %4 = getelementptr inbounds nuw i8, ptr %state, i64 2065
  store i8 0, ptr %4, align 1
  %5 = getelementptr inbounds nuw i8, ptr %state, i64 2067
  store i8 1, ptr %5, align 1
  %6 = tail call zeroext i1 (i1, ...) @__remill_flag_computation_zero(i1 noundef zeroext true, i32 noundef %3, i32 noundef %3, i32 noundef 0) #2
  %7 = zext i1 %6 to i8
  %8 = getelementptr inbounds nuw i8, ptr %state, i64 2071
  store i8 %7, ptr %8, align 1
  %9 = tail call zeroext i1 (i1, ...) @__remill_flag_computation_sign(i1 noundef zeroext false, i32 noundef %3, i32 noundef %3, i32 noundef 0) #2
  %10 = zext i1 %9 to i8
  %11 = getelementptr inbounds nuw i8, ptr %state, i64 2073
  store i8 %10, ptr %11, align 1
  %12 = getelementptr inbounds nuw i8, ptr %state, i64 2077
  store i8 0, ptr %12, align 1
  %13 = getelementptr inbounds nuw i8, ptr %state, i64 2069
  %14 = tail call zeroext i8 @__remill_undefined_8() #3
  store i8 %14, ptr %13, align 1
  store i64 %1, ptr %PC, align 8
  %15 = tail call ptr @__remill_missing_block(ptr %state, i64 %1, ptr %memory)
  ret ptr %15
}

; Function Attrs: noduplicate noinline nounwind optnone
declare dso_local zeroext i1 @__remill_flag_computation_zero(i1 noundef zeroext, ...) local_unnamed_addr #1

; Function Attrs: noduplicate noinline nounwind optnone
declare dso_local zeroext i1 @__remill_flag_computation_sign(i1 noundef zeroext, ...) local_unnamed_addr #1

; Function Attrs: noduplicate noinline nounwind optnone
declare dso_local zeroext i8 @__remill_undefined_8() local_unnamed_addr #1

; Function Attrs: noduplicate noinline nounwind optnone
declare dso_local ptr @__remill_missing_block(ptr noundef nonnull align 1, i64 noundef, ptr noundef) local_unnamed_addr #1

attributes #0 = { nounwind }
attributes #1 = { noduplicate noinline nounwind optnone "frame-pointer"="all" "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "tune-cpu"="generic" }
attributes #2 = { nobuiltin nounwind "no-builtins" }
attributes #3 = { alwaysinline nobuiltin nounwind "no-builtins" }
