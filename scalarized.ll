source_filename = "lifted_code"
target datalayout = "e-m:w-i64:64-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-windows-msvc-coff"

%struct.State = type { %struct.X86State }
%struct.X86State = type { %struct.ArchState, [32 x %union.VectorReg], %struct.ArithFlags, %union.anon, %struct.Segments, %struct.AddressSpace, %struct.GPR, %struct.X87Stack, %struct.MMX, %struct.FPUStatusFlags, [8 x i8], %union.FPU, %struct.SegmentCaches, %struct.K_REG }
%struct.ArchState = type { i32, i32, %union.anon }
%union.VectorReg = type { %union.vec512_t }
%union.vec512_t = type { %struct.uint64v8_t }
%struct.uint64v8_t = type { [8 x i64] }
%struct.ArithFlags = type { i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8 }
%union.anon = type { i64 }
%struct.Segments = type { i16, %union.SegmentSelector, i16, %union.SegmentSelector, i16, %union.SegmentSelector, i16, %union.SegmentSelector, i16, %union.SegmentSelector, i16, %union.SegmentSelector }
%union.SegmentSelector = type { i16 }
%struct.AddressSpace = type { i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg }
%struct.Reg = type { %union.anon }
%struct.GPR = type { i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg, i64, %struct.Reg }
%struct.X87Stack = type { [8 x %struct.anon.3] }
%struct.anon.3 = type { [6 x i8], %struct.float80_t }
%struct.float80_t = type { [10 x i8] }
%struct.MMX = type { [8 x %struct.anon.4] }
%struct.anon.4 = type { i64, %union.vec64_t }
%union.vec64_t = type { %struct.uint64v1_t }
%struct.uint64v1_t = type { [1 x i64] }
%struct.FPUStatusFlags = type { i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, i8, [2 x i8] }
%union.FPU = type { %struct.anon.11 }
%struct.anon.11 = type { %struct.FpuFXSAVE, [96 x i8] }
%struct.FpuFXSAVE = type { %union.SegmentSelector, %union.SegmentSelector, %union.FPUAbridgedTagWord, i8, i16, i32, %union.SegmentSelector, i16, i32, %union.SegmentSelector, i16, %union.FPUControlStatus, %union.FPUControlStatus, [8 x %struct.FPUStackElem], [16 x %union.vec128_t] }
%union.FPUAbridgedTagWord = type { i8 }
%union.FPUControlStatus = type { i32 }
%struct.FPUStackElem = type { %union.anon.9, [6 x i8] }
%union.anon.9 = type { %struct.float80_t }
%union.vec128_t = type { %struct.uint128v1_t }
%struct.uint128v1_t = type { [1 x i128] }
%struct.SegmentCaches = type { %struct.SegmentShadow, %struct.SegmentShadow, %struct.SegmentShadow, %struct.SegmentShadow, %struct.SegmentShadow, %struct.SegmentShadow }
%struct.SegmentShadow = type { %union.anon, i32, i32 }
%struct.K_REG = type { [8 x %struct.anon.16] }
%struct.anon.16 = type { i64, i64 }

; Function Attrs: nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none)
declare i8 @llvm.ctpop.i8(i8) #0

define i64 @xor_eax_eax(i64 %in_state_2216, i64 %in_state_2472, i64 %initial_pc, i8 %undefined_8_0) {
state.adapter:
  %local.state = alloca %struct.State, align 8
  %0 = getelementptr i8, ptr %local.state, i64 2216
  store i64 %in_state_2216, ptr %0, align 1
  %1 = getelementptr i8, ptr %local.state, i64 2472
  store i64 %in_state_2472, ptr %1, align 1
  br label %2

2:                                                ; preds = %state.adapter
  %EAX = getelementptr inbounds %struct.State, ptr %local.state, i32 0, i32 0, i32 6, i32 1, i32 0, i32 0
  %RAX = getelementptr inbounds %struct.State, ptr %local.state, i32 0, i32 0, i32 6, i32 1, i32 0, i32 0
  %BRANCH_TAKEN = alloca i8, align 1
  %RETURN_PC = alloca i64, align 8
  %MONITOR = alloca i64, align 8
  store i64 0, ptr %MONITOR, align 8
  %STATE = alloca ptr, align 8
  store ptr %local.state, ptr %STATE, align 8
  %MEMORY = alloca ptr, align 8
  store ptr null, ptr %MEMORY, align 8
  %NEXT_PC = alloca i64, align 8
  store i64 %initial_pc, ptr %NEXT_PC, align 8
  %PC = getelementptr inbounds %struct.State, ptr %local.state, i32 0, i32 0, i32 6, i32 33, i32 0, i32 0
  %CSBASE = alloca i64, align 8
  store i64 0, ptr %CSBASE, align 8
  %SSBASE = alloca i64, align 8
  store i64 0, ptr %SSBASE, align 8
  %ESBASE = alloca i64, align 8
  store i64 0, ptr %ESBASE, align 8
  %DSBASE = alloca i64, align 8
  store i64 0, ptr %DSBASE, align 8
  store i64 %initial_pc, ptr %NEXT_PC, align 8
  br label %3

3:                                                ; preds = %2
  %4 = load i64, ptr %NEXT_PC, align 8
  store i64 %4, ptr %PC, align 8
  %5 = add i64 %4, 2
  store i64 %5, ptr %NEXT_PC, align 8
  %6 = load i64, ptr %RAX, align 8
  %7 = load i32, ptr %EAX, align 4
  %8 = zext i32 %7 to i64
  %9 = load ptr, ptr %MEMORY, align 8
  %10 = trunc i64 %6 to i32
  %11 = xor i32 %7, %10
  %12 = zext i32 %11 to i64
  store i64 %12, ptr %RAX, align 8
  %13 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 1
  store i8 0, ptr %13, align 1
  %14 = trunc i32 %11 to i8
  %15 = call i8 @llvm.ctpop.i8(i8 %14)
  %16 = and i8 %15, 1
  %17 = xor i8 %16, 1
  %18 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 3
  store i8 %17, ptr %18, align 1
  %19 = icmp eq i32 %11, 0
  %20 = zext i1 %19 to i8
  %21 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 7
  store i8 %20, ptr %21, align 1
  %22 = icmp slt i32 %11, 0
  %23 = zext i1 %22 to i8
  %24 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 9
  store i8 %23, ptr %24, align 1
  %25 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 13
  store i8 0, ptr %25, align 1
  %26 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 5
  store i8 0, ptr %26, align 1
  store i8 %undefined_8_0, ptr %26, align 1
  store ptr %9, ptr %MEMORY, align 8
  br label %27

27:                                               ; preds = %3
  %28 = load i64, ptr %NEXT_PC, align 8
  store i64 %28, ptr %PC, align 8
  %29 = load ptr, ptr %MEMORY, align 8
  %30 = load i64, ptr %PC, align 8
  %31 = getelementptr i8, ptr %local.state, i64 2216
  %32 = load i64, ptr %31, align 1
  ret i64 %32
}

define { i8, i8, i8, i8, i8, i8, i64, i64 } @xor_eax_eax_delta(i64 %in_state_2216, i64 %in_state_2472, i64 %initial_pc, i8 %undefined_8_0) {
state.adapter:
  %local.state = alloca %struct.State, align 8
  %0 = getelementptr i8, ptr %local.state, i64 2216
  store i64 %in_state_2216, ptr %0, align 1
  %1 = getelementptr i8, ptr %local.state, i64 2472
  store i64 %in_state_2472, ptr %1, align 1
  br label %2

2:                                                ; preds = %state.adapter
  %EAX = getelementptr inbounds %struct.State, ptr %local.state, i32 0, i32 0, i32 6, i32 1, i32 0, i32 0
  %RAX = getelementptr inbounds %struct.State, ptr %local.state, i32 0, i32 0, i32 6, i32 1, i32 0, i32 0
  %BRANCH_TAKEN = alloca i8, align 1
  %RETURN_PC = alloca i64, align 8
  %MONITOR = alloca i64, align 8
  store i64 0, ptr %MONITOR, align 8
  %STATE = alloca ptr, align 8
  store ptr %local.state, ptr %STATE, align 8
  %MEMORY = alloca ptr, align 8
  store ptr null, ptr %MEMORY, align 8
  %NEXT_PC = alloca i64, align 8
  store i64 %initial_pc, ptr %NEXT_PC, align 8
  %PC = getelementptr inbounds %struct.State, ptr %local.state, i32 0, i32 0, i32 6, i32 33, i32 0, i32 0
  %CSBASE = alloca i64, align 8
  store i64 0, ptr %CSBASE, align 8
  %SSBASE = alloca i64, align 8
  store i64 0, ptr %SSBASE, align 8
  %ESBASE = alloca i64, align 8
  store i64 0, ptr %ESBASE, align 8
  %DSBASE = alloca i64, align 8
  store i64 0, ptr %DSBASE, align 8
  store i64 %initial_pc, ptr %NEXT_PC, align 8
  br label %3

3:                                                ; preds = %2
  %4 = load i64, ptr %NEXT_PC, align 8
  store i64 %4, ptr %PC, align 8
  %5 = add i64 %4, 2
  store i64 %5, ptr %NEXT_PC, align 8
  %6 = load i64, ptr %RAX, align 8
  %7 = load i32, ptr %EAX, align 4
  %8 = zext i32 %7 to i64
  %9 = load ptr, ptr %MEMORY, align 8
  %10 = trunc i64 %6 to i32
  %11 = xor i32 %7, %10
  %12 = zext i32 %11 to i64
  store i64 %12, ptr %RAX, align 8
  %13 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 1
  store i8 0, ptr %13, align 1
  %14 = trunc i32 %11 to i8
  %15 = call i8 @llvm.ctpop.i8(i8 %14)
  %16 = and i8 %15, 1
  %17 = xor i8 %16, 1
  %18 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 3
  store i8 %17, ptr %18, align 1
  %19 = icmp eq i32 %11, 0
  %20 = zext i1 %19 to i8
  %21 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 7
  store i8 %20, ptr %21, align 1
  %22 = icmp slt i32 %11, 0
  %23 = zext i1 %22 to i8
  %24 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 9
  store i8 %23, ptr %24, align 1
  %25 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 13
  store i8 0, ptr %25, align 1
  %26 = getelementptr inbounds %struct.X86State, ptr %local.state, i64 0, i32 2, i32 5
  store i8 0, ptr %26, align 1
  store i8 %undefined_8_0, ptr %26, align 1
  store ptr %9, ptr %MEMORY, align 8
  br label %27

27:                                               ; preds = %3
  %28 = load i64, ptr %NEXT_PC, align 8
  store i64 %28, ptr %PC, align 8
  %29 = load ptr, ptr %MEMORY, align 8
  %30 = load i64, ptr %PC, align 8
  %31 = getelementptr i8, ptr %local.state, i64 2065
  %32 = load i8, ptr %31, align 1
  %33 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } poison, i8 %32, 0
  %34 = getelementptr i8, ptr %local.state, i64 2067
  %35 = load i8, ptr %34, align 1
  %36 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %33, i8 %35, 1
  %37 = getelementptr i8, ptr %local.state, i64 2069
  %38 = load i8, ptr %37, align 1
  %39 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %36, i8 %38, 2
  %40 = getelementptr i8, ptr %local.state, i64 2071
  %41 = load i8, ptr %40, align 1
  %42 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %39, i8 %41, 3
  %43 = getelementptr i8, ptr %local.state, i64 2073
  %44 = load i8, ptr %43, align 1
  %45 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %42, i8 %44, 4
  %46 = getelementptr i8, ptr %local.state, i64 2077
  %47 = load i8, ptr %46, align 1
  %48 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %45, i8 %47, 5
  %49 = getelementptr i8, ptr %local.state, i64 2216
  %50 = load i64, ptr %49, align 1
  %51 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %48, i64 %50, 6
  %52 = getelementptr i8, ptr %local.state, i64 2472
  %53 = load i64, ptr %52, align 1
  %54 = insertvalue { i8, i8, i8, i8, i8, i8, i64, i64 } %51, i64 %53, 7
  ret { i8, i8, i8, i8, i8, i8, i64, i64 } %54
}

attributes #0 = { nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none) }
