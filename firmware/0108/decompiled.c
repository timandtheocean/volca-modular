// flash.bin - decompiled by Ghidra

// ---- Reset_Handler @ 08000200

/* WARNING: Removing unreachable block (ram,0x08000276) */

void Reset_Handler(void)

{
  bool bVar1;
  char cVar2;
  dword dVar3;
  undefined4 *puVar4;
  uint uVar5;
  int iVar6;
  undefined4 *puVar7;
  undefined4 unaff_lr;
  
  iVar6 = 0x4000;
  puVar4 = &DAT_20000000;
  do {
    puVar7 = puVar4;
    *puVar7 = 0;
    iVar6 = iVar6 + -1;
    puVar4 = puVar7 + 1;
  } while (iVar6 != 0);
  FPU_FPCCR = 0xc0000000;
  DataSynchronizationBarrier(0xf);
  InstructionSynchronizationBarrier(0xf);
  FPU_CPACR_CPACR = 0xf00000;
  DataSynchronizationBarrier(0xf);
  InstructionSynchronizationBarrier(0xf);
  FPU_FPSCR = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setThreadModePrivileged(1);
    bVar1 = (bool)isThreadMode();
    if (bVar1) {
      cVar2 = isUsingMainStack();
      setStackMode(cVar2 == '\x01');
    }
  }
  InstructionSynchronizationBarrier(0xf);
  *puVar7 = unaff_lr;
  puVar7[-1] = puVar7 + 1;
  dVar3 = GPIOB_MODER;
  GPIOB_MODER = dVar3 & 0xfffffcff;
  GPIOB_PUPDR = 0;
  FUN_08001f84();
  FUN_08000518();
  DAT_42400290 = 1;
  FUN_080006a2();
  DAT_4241029c = 1;
  uVar5 = FUN_08001178(1);
  DAT_2000e3c8 = uVar5;
  if (0x19 < (int)uVar5) goto LAB_080020ee;
  if (0x17 < (int)uVar5) goto LAB_080020fa;
  if (uVar5 == 7) goto LAB_080020fe;
  if ((6 < (int)uVar5) && (uVar5 - 0x10 < 2)) {
    FUN_08001c9c(0x11 - uVar5 & 0xff);
  }
  do {
    while( true ) {
      do {
        uVar5 = FUN_08014cb0();
LAB_080020ee:
      } while ((int)uVar5 < 0x20);
      if ((int)uVar5 < 0x22) break;
      if (uVar5 == 0xff) {
LAB_080020fa:
        FUN_08014c74();
LAB_080020fe:
        FUN_080156ac();
      }
    }
    FUN_08019b64(uVar5 & 0xff);
  } while( true );
}



// ---- NMI_Handler @ 08000282

void NMI_Handler(void)

{
  return;
}



// ---- FUN_08000288 @ 08000288

undefined4 FUN_08000288(void)

{
  bool bVar1;
  
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    enableIRQinterrupts(1);
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    enableFIQinterrupts(1);
  }
  return 1;
}



// ---- FUN_08000294 @ 08000294

undefined4 FUN_08000294(void)

{
  bool bVar1;
  
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    enableIRQinterrupts(0);
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    enableFIQinterrupts(0);
  }
  return 0;
}



// ---- FUN_0800045c @ 0800045c

void FUN_0800045c(undefined4 *param_1)

{
  code *pcVar1;
  
  pcVar1 = (code *)&DAT_080002a0;
  DAT_2000cf00 = param_1;
  do {
    *param_1 = *(undefined4 *)pcVar1;
    pcVar1 = pcVar1 + 4;
    param_1 = param_1 + 1;
  } while (pcVar1 < FUN_0800045c);
  return;
}



// ---- FUN_08000478 @ 08000478

void FUN_08000478(void)

{
  if (DAT_2000cf00 == (code *)0x0) {
    return;
  }
                    /* WARNING: Could not recover jumptable at 0x08000482. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*DAT_2000cf00)();
  return;
}



// ---- FUN_08000486 @ 08000486

void FUN_08000486(void)

{
  if (DAT_2000cf00 == 0) {
    return;
  }
                    /* WARNING: Could not recover jumptable at 0x08000494. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*(code *)(DAT_2000cf00 + 4))();
  return;
}



// ---- FUN_080004b8 @ 080004b8

void FUN_080004b8(undefined4 *param_1,undefined4 *param_2,uint param_3)

{
  if (((((uint)param_1 & 3) != 0) || (((uint)param_2 & 3) != 0)) || ((param_3 & 3) != 0)) {
    do {
      *(undefined1 *)param_1 = *(undefined1 *)param_2;
      param_1 = (undefined4 *)((int)param_1 + 1);
      param_2 = (undefined4 *)((int)param_2 + 1);
      param_3 = param_3 - 1;
    } while (param_3 != 0);
    return;
  }
  param_3 = param_3 >> 2;
  do {
    *param_1 = *param_2;
    param_1 = param_1 + 1;
    param_2 = param_2 + 1;
    param_3 = param_3 - 1;
  } while (param_3 != 0);
  return;
}



// ---- FUN_080004e8 @ 080004e8

void FUN_080004e8(undefined4 *param_1,uint param_2)

{
  while (param_2 != 0) {
    if ((((uint)param_1 & 3) == 0) && (3 < param_2)) {
      do {
        *param_1 = 0;
        param_1 = param_1 + 1;
        param_2 = param_2 - 4;
      } while (3 < param_2);
    }
    else {
      *(undefined1 *)param_1 = 0;
      param_1 = (undefined4 *)((int)param_1 + 1);
      param_2 = param_2 - 1;
    }
  }
  return;
}



// ---- FUN_080004ea @ 080004ea

void FUN_080004ea(uint *param_1,uint param_2,byte param_3)

{
  while (param_2 != 0) {
    if ((((uint)param_1 & 3) == 0) && (3 < param_2)) {
      do {
        *param_1 = (uint)CONCAT11(param_3,param_3) |
                   (uint)CONCAT11(param_3,param_3) << 0x18 | (uint)param_3 << 0x10;
        param_1 = param_1 + 1;
        param_2 = param_2 - 4;
      } while (3 < param_2);
    }
    else {
      *(byte *)param_1 = param_3;
      param_1 = (uint *)((int)param_1 + 1);
      param_2 = param_2 - 1;
    }
  }
  return;
}



// ---- FUN_08000518 @ 08000518

void FUN_08000518(void)

{
  dword dVar1;
  
  GPIOA_AFRH = 0x1774;
  GPIOA_AFRL = 0x22101320;
  dVar1 = GPIOA_MODER;
  GPIOA_MODER = dVar1 & 0x3fffffff;
  dVar1 = GPIOA_MODER;
  GPIOA_MODER = dVar1 | 0x40aaa9a8;
  dVar1 = GPIOA_OSPEEDR;
  GPIOA_OSPEEDR = dVar1 | 0xc3000303;
  GPIOA_OTYPER = 0x100;
  GPIOB_AFRH = 0x56550122;
  GPIOB_AFRL = 0x22001022;
  GPIOB_MODER = 0xaa2aa58a;
  dVar1 = GPIOB_OSPEEDR;
  GPIOB_OSPEEDR = dVar1 | 0xff0;
  GPIOC_AFRH = 0x40;
  GPIOC_AFRL = 0x5000000;
  GPIOC_MODER = 0x555964ff;
  GPIOC_OSPEEDR = 0xfff3cf00;
  GPIOC_PUPDR = 0;
  GPIOC_OTYPER = 0x200;
  GPIOD_MODER = 0x10;
  GPIOD_OSPEEDR = 0x30;
  GPIOD_PUPDR = 0x10;
  DAT_4241029c = 1;
  return;
}



// ---- FUN_080005c8 @ 080005c8

void FUN_080005c8(uint param_1)

{
  DAT_424102b4 = (byte)param_1 & 1;
  DAT_424102b8 = (char)((param_1 & 3) >> 1);
  DAT_424102bc = (char)((param_1 & 7) >> 2);
  return;
}



// ---- FUN_080005e4 @ 080005e4

void FUN_080005e4(void)

{
  dword dVar1;
  
  FUN_080005c8(3);
  dVar1 = GPIOC_MODER;
  GPIOC_MODER = dVar1 & 0xfffffff3;
  return;
}



// ---- FUN_080005fc @ 080005fc

void FUN_080005fc(undefined4 *param_1,uint param_2,uint param_3,uint param_4)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  
  *param_1 = 0;
  param_1[0xb] = param_2 - 1;
  uVar1 = param_3 & 1;
  if ((param_3 & 3) != 0) {
    if ((param_3 & 3) == 3) {
      param_1[6] = 0x6868;
    }
    else if (uVar1 == 0) {
      param_1[6] = 0x6800;
    }
    else {
      param_1[6] = 0x68;
    }
  }
  uVar2 = param_3 & 4;
  if ((param_3 & 0xc) != 0) {
    if ((param_3 & 0xc) == 0xc) {
      param_1[7] = 0x6868;
    }
    else if (uVar2 == 0) {
      param_1[7] = 0x6800;
    }
    else {
      param_1[7] = 0x68;
    }
  }
  if (uVar1 != 0) {
    uVar3 = 0;
    if ((param_4 & 1) != 0) {
      uVar3 = param_2 >> 1;
    }
    param_1[0xd] = uVar3;
  }
  if ((param_3 & 2) != 0) {
    uVar3 = 0;
    if ((param_4 & 2) != 0) {
      uVar3 = param_2 >> 1;
    }
    param_1[0xe] = uVar3;
  }
  if (uVar2 != 0) {
    uVar3 = 0;
    if ((param_4 & 4) != 0) {
      uVar3 = param_2 >> 1;
    }
    param_1[0xf] = uVar3;
  }
  if ((param_3 & 8) != 0) {
    uVar3 = 0;
    if ((param_4 & 8) != 0) {
      uVar3 = param_2 >> 1;
    }
    param_1[0x10] = uVar3;
  }
  if ((param_3 & 2) != 0) {
    uVar1 = uVar1 | 0x10;
  }
  if (uVar2 != 0) {
    uVar1 = uVar1 | 0x100;
  }
  if ((param_3 & 8) != 0) {
    uVar1 = uVar1 | 0x1000;
  }
  param_1[8] = uVar1;
  return;
}



// ---- FUN_080006a2 @ 080006a2

void FUN_080006a2(void)

{
  dword dVar1;
  
  FUN_080005fc(&TIM1_CR1,0x400,8,0);
  FUN_080005fc(0x40000000,0x400,0xf,0xb);
  FUN_080005fc(&TIM3_CR1,0x400,0xf,7);
  FUN_080005fc(&TIM4_CR1,0x400,0xf,0xc);
  FUN_080005fc(&TIM5_CR1,0x400,2);
  FUN_080005fc(&TIM9_CR1,0x400,1,0);
  TIM1_BDTR = 0x8000;
  TIM10_CCR1 = 0x7fff;
  TIM10_ARR = 0xffff;
  dVar1 = TIM10_DIER;
  TIM10_DIER = dVar1 | 3;
  dVar1 = TIM10_CR1;
  TIM10_CR1 = dVar1 | 5;
  NVIC_IPR6._1_1_ = 0x70;
  NVIC_ISER0 = 0x2000000;
  TIM11_ARR = 0xa21b;
  dVar1 = TIM9_CR1;
  TIM9_CR1 = dVar1 | 1;
  dVar1 = TIM5_CR1;
  TIM5_CR1 = dVar1 | 1;
  dVar1 = TIM4_CR1;
  TIM4_CR1 = dVar1 | 1;
  dVar1 = TIM3_CR1;
  TIM3_CR1 = dVar1 | 1;
  dVar1 = TIM2_CR1;
  TIM2_CR1 = dVar1 | 1;
  dVar1 = TIM1_CR1;
  TIM1_CR1 = dVar1 | 1;
  return;
}



// ---- TIM1_UP_TIM10_IRQHandler @ 080007a0

void TIM1_UP_TIM10_IRQHandler(void)

{
  dword dVar1;
  uint uVar2;
  
  TIM10_SR = 0xfffc;
  dVar1 = TIM10_CNT;
  uVar2 = DAT_2000df00 + 1;
  if (-((int)(dVar1 << 0x10) >> 0x1f) != (DAT_2000df00 + 1 & 1)) {
    uVar2 = DAT_2000df00 + 2;
  }
  DAT_2000df00 = uVar2;
  return;
}



// ---- FUN_080007d0 @ 080007d0

undefined4 FUN_080007d0(void)

{
  return DAT_2000df00;
}



// ---- FUN_080007dc @ 080007dc

void FUN_080007dc(void)

{
  int iVar1;
  int iVar2;
  
  ADC_Common_CCR = 1;
  ADC1_SMPR1 = 0xfff;
  ADC1_CR1 = 0x180;
  ADC1_CR2 = 0x803;
  ADC1_JSQR = 0x35294a;
  NVIC_IPR4._2_1_ = 0x80;
  NVIC_ISER0 = 0x40000;
  iVar2 = 0;
  do {
    iVar1 = iVar2 * 0x10;
    (&DAT_2000d05c)[iVar2] = 0xffff;
    (&DAT_2000d080)[iVar2] = 0xffff;
    iVar2 = iVar2 + 1;
    (&DAT_2000cf48)[iVar1] = 3;
  } while (iVar2 != 0x12);
  return;
}



// ---- FUN_08000848 @ 08000848

void FUN_08000848(int param_1)

{
  uint uVar1;
  
  uVar1 = (uint)(byte)(&DAT_0801a7ac)[param_1];
  ADC1_JSQR = uVar1 | 0x200000 | uVar1 << 5 | uVar1 << 10 | uVar1 << 0xf;
  return;
}



// ---- FUN_0800086c @ 0800086c

void FUN_0800086c(void)

{
  dword dVar1;
  
  if (DAT_2000d0a4 == '\0') {
    dVar1 = TIM10_CNT;
    DAT_2000e0ac = (undefined2)dVar1;
    FUN_08000848();
    DAT_4224009c = 1;
    DAT_42240158 = 1;
  }
  return;
}



// ---- ADC_IRQHandler @ 080008a0

void ADC_IRQHandler(void)

{
  dword dVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  bool bVar6;
  
  uVar2 = (uint)DAT_2000d0a4;
  uVar3 = (uint)DAT_2000d0a5;
  bVar6 = (DAT_2000d0a4 & 1) != 0;
  uVar4 = (uint)(DAT_2000d0a4 >> 1);
  dVar1 = ADC1_JDR1;
  if (bVar6) {
    iVar5 = 3;
  }
  else {
    iVar5 = 0;
  }
  iVar5 = uVar4 * 6 + uVar3 * 0x18 + iVar5;
  *(short *)(&DAT_2000df24 + iVar5 * 2) = (short)(dVar1 >> 3);
  dVar1 = ADC1_JDR2;
  *(short *)(&DAT_2000df24 + (iVar5 + 1) * 2) = (short)(dVar1 >> 3);
  dVar1 = ADC1_JDR3;
  *(short *)(&DAT_2000df24 + (iVar5 + 2) * 2) = (short)(dVar1 >> 3);
  if (bVar6) {
    if (uVar4 == 1) {
      dVar1 = ADC1_JDR3;
      *(short *)(&DAT_2000d0a6 + (uVar3 * 2 + 1) * 2) = (short)dVar1;
    }
    else if (uVar4 == 0) {
      dVar1 = ADC1_JDR3;
      *(short *)(&DAT_2000d0a6 + uVar3 * 4) = (short)dVar1;
    }
    else if (uVar4 == 2) {
      dVar1 = ADC1_JDR3;
      DAT_2000d0c6 = (undefined2)dVar1;
    }
    else {
      dVar1 = ADC1_JDR3;
      DAT_2000d0c8 = (undefined2)dVar1;
    }
  }
  ADC1_SR = 0;
  if (uVar2 < 7) {
    uVar2 = uVar2 + 1;
    DAT_2000d0a4 = (byte)uVar2;
    if (-1 < (int)(uVar2 * -0x80000000)) {
      FUN_08000848((uVar2 & 0xff) >> 1);
    }
    DAT_42240158 = 1;
  }
  else {
    if ((uVar3 + 1 & 0xff) == 8) {
      DAT_2000d0a5 = 0;
    }
    else {
      DAT_2000d0a5 = (byte)(uVar3 + 1);
    }
    FUN_080005c8(DAT_2000d0a5);
    DAT_2000d0a4 = '\0';
    dVar1 = TIM10_CNT;
    *(short *)(&DAT_2000df04 + (uint)DAT_2000e0a4 * 2) =
         (short)((dVar1 - DAT_2000e0ac & 0xffff) / 0x54);
    DAT_2000e0a4 = DAT_2000e0a4 + 1 & 0xf;
  }
  if ((DAT_2000d0a5 == 0) && (DAT_2000d0a4 == '\0')) {
    uVar3 = (uint)DAT_2000d0d4;
    uVar2 = (uint)(0x80f < uVar3);
    if ((uVar3 - 0x640 < 0x1d0) || (0xa3f < uVar3)) {
      uVar2 = uVar2 | 2;
    }
    if (0xaff < DAT_2000d0d8) {
      uVar2 = uVar2 | 4;
    }
    iVar5 = 0;
LAB_08000986:
    do {
      if ((&DAT_2000d0ef)[iVar5] == '\0') {
        uVar3 = uVar2 & 1;
        if (*(byte *)(iVar5 * 4 + 0x221a1dc0) != uVar3) {
          (&DAT_2000d0ef)[iVar5] = 5;
          *(char *)(iVar5 * 4 + 0x221a1dc0) = (char)uVar3;
          if (iVar5 == 1) {
            if (uVar3 != 0) {
              iVar5 = 2;
              uVar2 = uVar2 >> 1;
              goto LAB_08000986;
            }
            DAT_2000e0b0 = DAT_2000e0b0 + 1;
            DAT_2000e0a8 = DAT_2000e0a8 + 1;
          }
        }
      }
      else {
        (&DAT_2000d0ef)[iVar5] = (&DAT_2000d0ef)[iVar5] + -1;
      }
      iVar5 = iVar5 + 1;
      uVar2 = uVar2 >> 1;
    } while (iVar5 != 3);
  }
  return;
}



// ---- FUN_08000a58 @ 08000a58

void FUN_08000a58(int param_1,int param_2)

{
  char cVar1;
  ushort uVar2;
  undefined2 uVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  char cVar7;
  
  iVar5 = param_1 * 0x10;
  cVar7 = (&DAT_2000cf48)[iVar5];
  if ((cVar7 == '\x03') && ((&DAT_2000cf4a)[iVar5] == '\0')) {
    cVar7 = (&DAT_2000cf49)[iVar5];
    (&DAT_2000cf49)[iVar5] = cVar7 + '\x01';
    if ((char)(cVar7 + '\x01') != '\x02') {
      return;
    }
    (&DAT_2000cf4a)[iVar5] = 1;
    *(short *)(&DAT_2000cf3e + iVar5) = (short)param_2;
    (&DAT_2000cf49)[iVar5] = 0;
    cVar7 = (&DAT_0801a7b0)[param_1];
    *(undefined2 *)(&DAT_2000cf42 + iVar5) = 0;
    if (cVar7 < 0) {
      return;
    }
    *(short *)(&DAT_2000d0f2 + cVar7 * 2) = (short)(param_2 << 3);
    return;
  }
  if (-1 < (char)(&DAT_0801a7b0)[param_1]) {
    iVar5 = (char)(&DAT_0801a7b0)[param_1] * 2;
    uVar4 = param_2 + ((uint)*(ushort *)(&DAT_2000d0f2 + iVar5) * 7 >> 3);
    *(short *)(&DAT_2000d0f2 + iVar5) = (short)uVar4;
    (&DAT_2000d0ca)[param_1] = (short)((int)((uVar4 & 0xffff) + 4) >> 3);
    return;
  }
  uVar2 = *(ushort *)(&DAT_2000cf3e + iVar5);
  *(short *)(&DAT_2000cf3e + iVar5) = (short)param_2;
  uVar4 = (uint)uVar2 + param_2 & 0xffff;
  if (cVar7 == '\x03') {
    cVar7 = (&DAT_2000cf49)[iVar5];
    uVar6 = uVar4 + *(ushort *)(&DAT_2000cf42 + iVar5) & 0xffff;
    *(short *)(&DAT_2000cf42 + iVar5) = (short)(uVar4 + *(ushort *)(&DAT_2000cf42 + iVar5));
    (&DAT_2000cf49)[iVar5] = cVar7 + '\x01';
    if ((char)(cVar7 + '\x01') == '\x04') {
      uVar3 = (undefined2)(uVar6 >> 2);
      *(undefined2 *)(&DAT_2000cf3c + iVar5) = uVar3;
      (&DAT_2000cf48)[iVar5] = 0;
      (&DAT_2000cf4a)[iVar5] = 0;
      *(undefined2 *)(&DAT_2000cf46 + iVar5) = uVar3;
      (&DAT_2000cf49)[iVar5] = 0;
      (&DAT_2000d0ca)[param_1] = (short)(uVar6 >> 3);
      return;
    }
    return;
  }
  uVar3 = (undefined2)((uint)uVar2 + param_2);
  if (cVar7 == '\0') {
    if ((int)(uVar4 - *(ushort *)(&DAT_2000cf3c + iVar5)) < -0x10) {
      cVar7 = '\x02';
    }
    else if ((int)(uVar4 - *(ushort *)(&DAT_2000cf3c + iVar5)) < 0x11) {
      cVar7 = '\0';
    }
    else {
      cVar7 = '\x01';
    }
    if ((&DAT_2000cf4a)[iVar5] == cVar7) {
      if ((cVar7 != '\0') &&
         (cVar1 = (&DAT_2000cf49)[iVar5], (&DAT_2000cf49)[iVar5] = cVar1 + '\x01',
         (char)(cVar1 + '\x01') == '\x06')) {
        (&DAT_2000cf48)[iVar5] = cVar7;
        *(undefined2 *)(&DAT_2000cf3c + iVar5) = uVar3;
        (&DAT_2000cf49)[iVar5] = 0;
        (&DAT_2000cf4a)[iVar5] = 0;
      }
    }
    else {
      (&DAT_2000cf4a)[iVar5] = cVar7;
      (&DAT_2000cf49)[iVar5] = 0;
    }
  }
  else {
    if ((uVar4 - *(ushort *)(&DAT_2000cf40 + iVar5)) + 6 < 0xd) {
      cVar7 = (&DAT_2000cf49)[iVar5];
      if (cVar7 == '\0') {
        *(undefined2 *)(&DAT_2000cf42 + iVar5) = 0;
      }
      uVar2 = *(ushort *)(&DAT_2000cf42 + iVar5);
      *(short *)(&DAT_2000cf42 + iVar5) = (short)(uVar2 + uVar4);
      (&DAT_2000cf49)[iVar5] = cVar7 + '\x01';
      if (cVar7 == '\x03') {
        *(short *)(&DAT_2000cf3c + iVar5) = (short)((uVar2 + uVar4 & 0xffff) >> 2);
        *(undefined2 *)(&DAT_2000cf48 + iVar5) = 0;
        (&DAT_2000cf4a)[iVar5] = 0;
      }
    }
    else {
      (&DAT_2000cf49)[iVar5] = 0;
      *(undefined2 *)(&DAT_2000cf40 + iVar5) = uVar3;
    }
    if ((&DAT_2000cf48)[iVar5] != '\0') {
      if ((int)(uVar4 - *(ushort *)(&DAT_2000cf3c + iVar5)) < 0) {
        cVar7 = '\x02';
      }
      else {
        if (uVar4 == *(ushort *)(&DAT_2000cf3c + iVar5)) goto LAB_08000b5c;
        cVar7 = '\x01';
      }
      if ((&DAT_2000cf48)[iVar5] == cVar7) {
        *(undefined2 *)(&DAT_2000cf3c + iVar5) = uVar3;
        (&DAT_2000cf4a)[iVar5] = 0;
      }
      else {
        cVar1 = (&DAT_2000cf4a)[iVar5];
        (&DAT_2000cf4a)[iVar5] = cVar1 + '\x01';
        if ((char)(cVar1 + '\x01') == '\x04') {
          (&DAT_2000cf48)[iVar5] = cVar7;
          *(undefined2 *)(&DAT_2000cf3c + iVar5) = uVar3;
          (&DAT_2000cf4a)[iVar5] = 0;
          (&DAT_2000cf49)[iVar5] = 0;
        }
      }
    }
  }
LAB_08000b5c:
  uVar2 = *(ushort *)(&DAT_2000cf46 + iVar5);
  *(short *)(&DAT_2000cf46 + iVar5) =
       (short)((uint)*(ushort *)(&DAT_2000cf3c + iVar5) + (uint)uVar2 >> 1);
  (&DAT_2000d0ca)[param_1] = (short)((uint)*(ushort *)(&DAT_2000cf3c + iVar5) + (uint)uVar2 >> 2);
  return;
}



// ---- FUN_08000be4 @ 08000be4

undefined1 FUN_08000be4(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 extraout_r2;
  uint uVar1;
  int iVar2;
  int iVar3;
  bool bVar4;
  
  uVar1 = (uint)DAT_2000d0fa;
  if (DAT_2000d0a5 != uVar1) {
    iVar2 = uVar1 << 1;
    iVar3 = 0;
    do {
      FUN_08000a58(iVar2,(*(ushort *)(&DAT_2000d0a6 + iVar2 * 2) & 0x7fff) >> 3,param_3,
                   &DAT_2000cf3c + iVar2 * 2,param_4);
      bVar4 = iVar3 == 1;
      iVar3 = iVar3 + 1;
      if (bVar4) {
        iVar2 = 0x10;
      }
      else {
        iVar2 = iVar2 + 1;
      }
      param_3 = extraout_r2;
    } while (iVar3 != 4);
    if ((uVar1 + 1 & 0xff) == 8) {
      DAT_2000d0fa = 0;
      if (DAT_2000d038 != '\x03') {
        DAT_2000d0fb = 1;
        DAT_2000d0fc = 1;
      }
    }
    else {
      DAT_2000d0fa = (byte)(uVar1 + 1);
    }
  }
  return DAT_2000d0fb;
}



// ---- FUN_08000c4c @ 08000c4c

undefined2 FUN_08000c4c(int param_1)

{
  undefined2 uVar1;
  
  if (param_1 < 0x12) {
    uVar1 = (&DAT_2000d0ca)[param_1];
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}



// ---- FUN_08000c64 @ 08000c64

byte FUN_08000c64(int param_1)

{
  byte bVar1;
  
  bVar1 = *(byte *)(param_1 * 4 + 0x221a1dc0);
  if (bVar1 != *(byte *)(param_1 * 4 + 0x221a2000)) {
    *(byte *)(param_1 * 4 + 0x221a2000) = bVar1;
    bVar1 = bVar1 | 2;
  }
  return bVar1;
}



// ---- FUN_08000ca0 @ 08000ca0

void FUN_08000ca0(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = ((&DAT_2000d104)[param_1 * 6] + 0x2100000) * 0x20;
  if (param_2 == 0) {
    *(undefined1 *)(iVar1 + 0x3c) = 0;
    return;
  }
  *(undefined1 *)(iVar1 + 0x3c) = 1;
  return;
}



// ---- FUN_08000cc4 @ 08000cc4

void FUN_08000cc4(int param_1,int param_2,int param_3)

{
  undefined1 *puVar1;
  ushort uVar2;
  int iVar3;
  uint uVar4;
  
  iVar3 = *(int *)(&DAT_08002128 + param_1 * 4);
  (&DAT_2000d104)[param_1 * 6] = iVar3;
  puVar1 = (undefined1 *)((iVar3 + 0x2100000) * 0x20);
  (&DAT_2000d116)[param_1 * 0x18] = 0;
  (&DAT_2000d115)[param_1 * 0x18] = 0;
  *puVar1 = 0;
  if (399999 < param_3) {
    param_3 = 400000;
  }
  uVar4 = 0x278d000 / (param_3 * 0x19);
  if (uVar4 < 0x1000) {
    uVar2 = (ushort)uVar4 | 0xc000;
  }
  else {
    uVar2 = 0xcfff;
  }
  *(uint *)(iVar3 + 0x1c) = (uint)uVar2;
  *(int *)(iVar3 + 8) = param_2 << 1;
  *(undefined4 *)(iVar3 + 4) = 0x29;
  *(undefined4 *)(iVar3 + 0x20) = 0xd;
  *puVar1 = 1;
  return;
}



// ---- FUN_08000d30 @ 08000d30

undefined4 FUN_08000d30(int param_1,undefined1 param_2,undefined4 param_3,undefined1 param_4)

{
  dword dVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  
  iVar5 = param_1 * 0x18;
  if ((&DAT_2000d115)[iVar5] == '\0') {
    *(undefined2 *)(&DAT_2000d114 + iVar5) = 0x100;
    (&DAT_2000d116)[iVar5] = 0;
    (&DAT_2000d118)[iVar5] = param_4;
    (&DAT_2000d117)[iVar5] = param_4;
    iVar3 = (&DAT_2000d104)[param_1 * 6];
    (&DAT_2000d119)[iVar5] = param_2;
    *(undefined4 *)(&DAT_2000d108 + iVar5) = param_3;
    *(undefined1 *)((iVar3 + 0x2100000) * 0x20 + 0x2c) = 0;
    *(undefined1 *)(((&DAT_2000d104)[param_1 * 6] + 0x2100001) * 0x20) = 1;
    dVar1 = TIM10_CNT;
    uVar4 = DAT_2000df00;
    if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
      uVar4 = DAT_2000df00 + 1;
    }
    (&DAT_2000d10c)[param_1 * 6] = dVar1 | (uVar4 >> 1) << 0x10;
    *(undefined4 *)(&DAT_2000d110 + param_1 * 0x18) = 0x29040;
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  return uVar2;
}



// ---- FUN_08000db8 @ 08000db8

undefined4 FUN_08000db8(int param_1,undefined1 param_2,undefined4 param_3,undefined1 param_4)

{
  dword dVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  
  iVar5 = param_1 * 0x18;
  if ((&DAT_2000d115)[iVar5] == '\0') {
    *(undefined2 *)(&DAT_2000d114 + iVar5) = 0x101;
    (&DAT_2000d116)[iVar5] = 0;
    (&DAT_2000d118)[iVar5] = param_4;
    (&DAT_2000d117)[iVar5] = param_4;
    iVar3 = (&DAT_2000d104)[param_1 * 6];
    (&DAT_2000d119)[iVar5] = param_2;
    *(undefined4 *)(&DAT_2000d108 + iVar5) = param_3;
    *(undefined1 *)((iVar3 + 0x2100000) * 0x20 + 0x2c) = 0;
    *(undefined1 *)(((&DAT_2000d104)[param_1 * 6] + 0x2100000) * 0x20 + 0x28) = 1;
    *(undefined1 *)(((&DAT_2000d104)[param_1 * 6] + 0x2100001) * 0x20) = 1;
    dVar1 = TIM10_CNT;
    uVar4 = DAT_2000df00;
    if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
      uVar4 = DAT_2000df00 + 1;
    }
    (&DAT_2000d10c)[param_1 * 6] = dVar1 | (uVar4 >> 1) << 0x10;
    *(undefined4 *)(&DAT_2000d110 + param_1 * 0x18) = 0x29040;
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  return uVar2;
}



// ---- FUN_08000e68 @ 08000e68

void FUN_08000e68(int param_1)

{
  int iVar1;
  
  iVar1 = param_1 * 0x18;
  if ((*(uint *)((&DAT_2000d104)[param_1 * 6] + 0x14) & 0x400) != 0) {
    *(undefined1 *)(((&DAT_2000d104)[param_1 * 6] + 0x2100014) * 0x20 + 0x28) = 0;
    *(undefined1 *)(((&DAT_2000d104)[param_1 * 6] + 0x2100000) * 0x20 + 0x24) = 1;
    (&DAT_2000d115)[iVar1] = 0x20;
    (&DAT_2000d116)[iVar1] = 1;
    *(undefined4 *)(&DAT_2000d110 + iVar1) = 42000;
  }
  return;
}



// ---- FUN_08000eac @ 08000eac

void FUN_08000eac(void)

{
  byte bVar1;
  byte bVar2;
  dword dVar3;
  byte *pbVar4;
  undefined4 uVar5;
  char cVar6;
  uint uVar7;
  int iVar8;
  undefined1 *puVar9;
  int *piVar10;
  int iVar11;
  
  dVar3 = TIM10_CNT;
  uVar7 = DAT_2000df00;
  if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar3 < 0x4000)) {
    uVar7 = DAT_2000df00 + 1;
  }
  DAT_2000e0b4 = dVar3 | (uVar7 >> 1) << 0x10;
  piVar10 = &DAT_2000d104;
  iVar11 = 0;
  do {
    iVar8 = *piVar10;
    if ((iVar8 != 0) && (bVar1 = *(byte *)((int)piVar10 + 0x11), bVar1 != 0)) {
      if (bVar1 == 0x10) {
        bVar2 = *(byte *)(piVar10 + 5);
        if (bVar2 == 0) {
          *(undefined1 *)((iVar8 + 0x2100000) * 0x20 + 0x24) = 1;
          *(undefined1 *)((int)piVar10 + 0x11) = 0x20;
          piVar10[3] = 42000;
        }
        else if (*(int *)(iVar8 + 0x14) << 0x18 < 0) {
          pbVar4 = (byte *)piVar10[1];
          piVar10[1] = (int)(pbVar4 + 1);
          *(uint *)(iVar8 + 0x10) = (uint)*pbVar4;
          uVar7 = bVar2 - 1;
          *(char *)(piVar10 + 5) = (char)uVar7;
          if ((*(uint *)(iVar8 + 0x14) & 4 & uVar7 & 0xff) != 0) {
            piVar10[1] = (int)(pbVar4 + 2);
            *(uint *)(iVar8 + 0x10) = (uint)pbVar4[1];
            *(byte *)(piVar10 + 5) = bVar2 - 2;
          }
          *(undefined1 *)((int)piVar10 + 0x11) = 0x11;
          piVar10[3] = 0x52080;
        }
        else {
LAB_0800100e:
          FUN_08000e68(iVar11);
        }
      }
      else if (bVar1 < 0x11) {
        if (bVar1 == 1) {
          if (*(int *)(iVar8 + 0x14) << 0x1f < 0) {
            uVar7 = (uint)(byte)(*(char *)((int)piVar10 + 0x15) << 1);
            if ((char)piVar10[4] == '\x01') {
              uVar7 = uVar7 | 1;
            }
            *(uint *)(iVar8 + 0x10) = uVar7;
            *(undefined1 *)((int)piVar10 + 0x11) = 2;
            piVar10[3] = 0x52080;
          }
        }
        else if (bVar1 == 2) {
          if (-1 < *(int *)(iVar8 + 0x14) << 0x1e) goto LAB_0800100e;
          if ((char)piVar10[4] == '\0') {
            piVar10[3] = 0x52080;
            *(undefined1 *)((int)piVar10 + 0x11) = 0x10;
          }
          else {
            if (*(byte *)(piVar10 + 5) - 1 < 2) {
              *(undefined1 *)((iVar8 + 0x2100000) * 0x20 + 0x28) = 0;
              if ((char)piVar10[5] == '\x02') {
                *(undefined1 *)((*piVar10 + 0x2100000) * 0x20 + 0x2c) = 1;
              }
            }
            else if (2 < *(byte *)(piVar10 + 5)) {
              *(undefined1 *)((iVar8 + 0x2100000) * 0x20 + 0x28) = 1;
            }
            if (*(byte *)(piVar10 + 5) < 2) {
              *(undefined1 *)((*piVar10 + 0x2100000) * 0x20 + 0x24) = 1;
            }
            *(undefined1 *)((int)piVar10 + 0x11) = 0x18;
            piVar10[3] = 0x52080;
          }
        }
      }
      else if (bVar1 == 0x11) {
        if (-1 < *(int *)(iVar8 + 0x14) << 0x1d) goto LAB_0800100e;
        *(undefined1 *)((int)piVar10 + 0x11) = 0x10;
        piVar10[3] = 0x52080;
      }
      else if (bVar1 == 0x18) {
        bVar2 = *(byte *)(piVar10 + 5);
        if ((bVar2 == 1) || (3 < bVar2)) {
          if (*(int *)(iVar8 + 0x14) << 0x19 < 0) goto LAB_0800107a;
          if (*(int *)(iVar8 + 0x14) << 0x1b < 0) {
            *(uint *)(iVar8 + 0x14) = *(uint *)(iVar8 + 0x14) & 0xffffffef;
            *(undefined1 *)((int)piVar10 + 0x11) = 0x20;
            piVar10[3] = 42000;
          }
        }
        else if (*(int *)(iVar8 + 0x14) << 0x1d < 0) {
          iVar8 = (iVar8 + 0x2100000) * 0x20;
          if (bVar2 == 2) {
            *(undefined1 *)(iVar8 + 0x24) = 1;
          }
          else {
            *(undefined1 *)(iVar8 + 0x28) = 0;
          }
LAB_0800107a:
          uVar5 = *(undefined4 *)(*piVar10 + 0x10);
          puVar9 = (undefined1 *)piVar10[1];
          piVar10[1] = (int)(puVar9 + 1);
          *puVar9 = (char)uVar5;
          cVar6 = (char)piVar10[5] + -1;
          *(char *)(piVar10 + 5) = cVar6;
          if (cVar6 == '\x01') {
LAB_080010d8:
            uVar5 = *(undefined4 *)(*piVar10 + 0x10);
            puVar9 = (undefined1 *)piVar10[1];
            piVar10[1] = (int)(puVar9 + 1);
            *puVar9 = (char)uVar5;
            *(char *)(piVar10 + 5) = (char)piVar10[5] + -1;
          }
          else if (((cVar6 != '\0') && (cVar6 != '\x02')) && (*(int *)(*piVar10 + 0x14) << 0x1d < 0)
                  ) {
            if (cVar6 == '\x03') {
              *(undefined1 *)((*piVar10 + 0x2100000) * 0x20 + 0x28) = 0;
            }
            goto LAB_080010d8;
          }
          if ((char)piVar10[5] == '\0') {
            *(undefined1 *)((int)piVar10 + 0x11) = 0x20;
            piVar10[3] = 42000;
          }
          dVar3 = TIM10_CNT;
          uVar7 = DAT_2000df00;
          if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar3 < 0x4000)) {
            uVar7 = DAT_2000df00 + 1;
          }
          piVar10[2] = dVar3 | (uVar7 >> 1) << 0x10;
        }
      }
      if (*(byte *)((int)piVar10 + 0x11) == bVar1) {
        if (piVar10[3] != 0) {
          dVar3 = TIM10_CNT;
          uVar7 = DAT_2000df00;
          if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar3 < 0x4000)) {
            uVar7 = DAT_2000df00 + 1;
          }
          DAT_2000e0b8 = dVar3 | (uVar7 >> 1) << 0x10;
          if ((uint)piVar10[3] <= DAT_2000e0b8 - piVar10[2]) {
            if (bVar1 != 0x20) {
              *(undefined1 *)((int)piVar10 + 0x12) = 1;
              *(undefined1 *)((int)piVar10 + 0x11) = 0x20;
              piVar10[3] = 42000;
              goto LAB_08000f04;
            }
            *(undefined1 *)((int)piVar10 + 0x11) = 0;
          }
        }
      }
      else {
LAB_08000f04:
        dVar3 = TIM10_CNT;
        uVar7 = DAT_2000df00;
        if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar3 < 0x4000)) {
          uVar7 = DAT_2000df00 + 1;
        }
        piVar10[2] = dVar3 | (uVar7 >> 1) << 0x10;
      }
    }
    iVar11 = iVar11 + 1;
    piVar10 = piVar10 + 6;
    if (iVar11 == 3) {
      return;
    }
  } while( true );
}



// ---- FUN_08001158 @ 08001158

undefined4 FUN_08001158(int param_1)

{
  undefined4 uVar1;
  
  if ((&DAT_2000d115)[param_1 * 0x18] != '\0') {
    return 1;
  }
  if ((&DAT_2000d116)[param_1 * 0x18] == '\0') {
    uVar1 = 0;
  }
  else {
    uVar1 = 2;
  }
  return uVar1;
}



// ---- FUN_08001178 @ 08001178

char FUN_08001178(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  dword dVar1;
  dword dVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  char *pcVar6;
  int iVar7;
  uint uVar8;
  uint uVar9;
  
  if (param_1 != 0) {
    DAT_424102a0 = 1;
    dVar1 = TIM10_CNT;
    uVar8 = 0;
    do {
      do {
        if (uVar8 == 42000) {
          uVar8 = 0;
          DAT_424102a0 = 0;
          dVar1 = TIM10_CNT;
          goto LAB_080011f6;
        }
        dVar2 = TIM10_CNT;
      } while ((dVar2 - ((dVar1 & 0xffff) + uVar8 & 0xffff) & 0xffff) < 0x54);
      uVar8 = uVar8 + 0x54 & 0xffff;
    } while( true );
  }
LAB_0800117c:
  DAT_2000d155 = 3;
  iVar7 = 0;
  do {
    (&DAT_2000d14c)[iVar7] = 0;
    iVar7 = iVar7 + 1;
  } while (iVar7 != 9);
  DAT_2000d14c = 0;
  iVar7 = 100;
LAB_08001194:
  FUN_08000d30(2,8,&DAT_2000d14c,10);
  do {
    FUN_08000eac();
    iVar4 = FUN_08001158(2);
  } while (iVar4 == 1);
  if (iVar4 != 0) {
    dVar1 = TIM10_CNT;
    uVar8 = 0;
    do {
      do {
        if (uVar8 == 0x4820) {
          iVar7 = iVar7 + -1;
          if (iVar7 == 0) goto LAB_080011ca;
          goto LAB_08001194;
        }
        dVar2 = TIM10_CNT;
      } while ((dVar2 - (uVar8 + (dVar1 & 0xffff) & 0xffff) & 0xffff) < 0x54);
      uVar8 = uVar8 + 0x54 & 0xffff;
    } while( true );
  }
  dVar1 = TIM10_CNT;
  uVar8 = 0;
  do {
    do {
      if (uVar8 == 0x4820) {
        iVar7 = 100;
LAB_08001272:
        FUN_08000db8(2,8,&DAT_2000d157,0x14);
        do {
          FUN_08000eac();
          iVar4 = FUN_08001158(2);
        } while (iVar4 == 1);
        if ((iVar4 == 0) && (-1 < (int)((uint)DAT_2000d15f << 0x1f))) {
          if (DAT_2000d16a == '\0') {
            DAT_2000d16c = CONCAT11(DAT_2000d166,DAT_2000d168);
            uVar5 = (uint)DAT_2000d161;
            uVar8 = 0;
            uVar9 = 0;
            do {
              if ((uVar5 & 3) != 0) {
                uVar9 = uVar9 | 1 << (uVar8 & 0xff) & 0xffU;
              }
              uVar8 = uVar8 + 1;
              uVar5 = uVar5 >> 2;
            } while (uVar8 != 8);
            DAT_2000d16e = (ushort)DAT_2000d160;
            for (pcVar6 = "\x01 ";
                (cVar3 = *pcVar6, cVar3 != '\0' &&
                ((pcVar6[1] != DAT_2000d160 || ((byte)pcVar6[2] != uVar9)))); pcVar6 = pcVar6 + 4) {
            }
          }
          else {
LAB_080011ca:
            cVar3 = -1;
          }
          return cVar3;
        }
        dVar1 = TIM10_CNT;
        uVar8 = 0;
        do {
          do {
            if (uVar8 == 0x4820) {
              iVar7 = iVar7 + -1;
              if (iVar7 == 0) goto LAB_080011ca;
              goto LAB_08001272;
            }
            dVar2 = TIM10_CNT;
          } while ((dVar2 - (uVar8 + (dVar1 & 0xffff) & 0xffff) & 0xffff) < 0x54);
          uVar8 = uVar8 + 0x54 & 0xffff;
        } while( true );
      }
      dVar2 = TIM10_CNT;
    } while ((dVar2 - ((dVar1 & 0xffff) + uVar8 & 0xffff) & 0xffff) < 0x54);
    uVar8 = uVar8 + 0x54 & 0xffff;
  } while( true );
LAB_080011f6:
  do {
    if (uVar8 == 0xd140) {
      FUN_08000cc4(2,0,300000,0xd140,param_4);
      dVar1 = TIM10_CNT;
      iVar7 = 300000;
      uVar8 = dVar1 & 0xffff;
      while (iVar7 != 0) {
        dVar1 = TIM10_CNT;
        if (0x53 < (dVar1 - uVar8 & 0xffff)) {
          iVar7 = iVar7 + -1;
          uVar8 = uVar8 + 0x54 & 0xffff;
        }
      }
      goto LAB_0800117c;
    }
    dVar2 = TIM10_CNT;
  } while ((dVar2 - ((dVar1 & 0xffff) + uVar8 & 0xffff) & 0xffff) < 0x54);
  uVar8 = uVar8 + 0x54 & 0xffff;
  goto LAB_080011f6;
}



// ---- FUN_08001334 @ 08001334

undefined2 FUN_08001334(void)

{
  return DAT_2000d16c;
}



// ---- FUN_08001340 @ 08001340

void FUN_08001340(void)

{
  DAT_2000d170 = 1;
  return;
}



// ---- FUN_08001350 @ 08001350

void FUN_08001350(void)

{
  byte bVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  
  if (DAT_2000d1a0 == 0) {
    uVar3 = DAT_2000d174;
  }
  else {
    uVar3 = DAT_2000d1a4;
  }
  uVar2 = (DAT_2000d190 & DAT_2000d1a8 ^ DAT_2000d178 ^ DAT_2000d180 ^ DAT_2000d19c & DAT_2000d188)
          << 4;
  uVar3 = (DAT_2000d18c & DAT_2000d1a8 ^ DAT_2000d17c ^ DAT_2000d1ac ^ DAT_2000d194 & DAT_2000d1b0 ^
          uVar3 ^ DAT_2000d184 & DAT_2000d19c) << 0x10;
  iVar4 = 0;
  do {
    bVar1 = (byte)uVar2 & 0x10 | (byte)uVar3 & 0xf;
    iVar5 = iVar4 + 1;
    if (iVar4 == 7) {
      bVar1 = bVar1 | 0x80;
    }
    (&DAT_2000d14d)[iVar4] = bVar1;
    uVar3 = uVar3 >> 4;
    uVar2 = uVar2 >> 1;
    iVar4 = iVar5;
  } while (iVar5 != 8);
  return;
}



// ---- FUN_080013c8 @ 080013c8

void FUN_080013c8(int param_1,uint param_2,int param_3)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  
  if ((0x27 < param_2) || (param_2 - 0x10 < 0x14)) {
    return;
  }
  iVar1 = param_1 * 2 + (param_2 >> 5);
  uVar3 = 1 << (param_2 & 0x1f);
  uVar2 = (&DAT_2000d174)[iVar1];
  if (param_3 == 0) {
    (&DAT_2000d174)[iVar1] = uVar2 & ~uVar3;
  }
  else if (param_3 == 1) {
    (&DAT_2000d174)[iVar1] = uVar3 | uVar2;
  }
  else {
    (&DAT_2000d174)[iVar1] = uVar3 ^ uVar2;
  }
  FUN_08001350();
  return;
}



// ---- FUN_08001414 @ 08001414

void FUN_08001414(int param_1,undefined4 param_2,undefined2 param_3)

{
  *(undefined2 *)(&DAT_2000d174 + param_1 * 2) = param_3;
  FUN_08001350();
  return;
}



// ---- FUN_08001424 @ 08001424

void FUN_08001424(uint param_1,char param_2)

{
  if (param_1 < 0x20) {
    (&DAT_2000d1b4)[param_1] = 0x14;
    (&DAT_2000d1d4)[param_1] = param_2 * '\x02' + -1;
    DAT_2000d1ac = 1 << (param_1 & 0xff) | DAT_2000d1ac;
    FUN_08001350();
    return;
  }
  return;
}



// ---- FUN_08001458 @ 08001458

void FUN_08001458(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  switch(DAT_2000d1f4) {
  case 0:
    FUN_08000ca0(2,1,param_3,DAT_2000d1f4,param_4);
    DAT_424102a0 = 1;
    DAT_2000d1f4 = 1;
    DAT_2000d1f6 = 4;
    return;
  case 1:
    if (DAT_2000d170 == '\0') {
      return;
    }
    DAT_2000d1f6 = DAT_2000d1f6 + -1;
    if (DAT_2000d1f6 == 0) {
      FUN_08000ca0(2,0,param_3,DAT_2000d170,param_4);
      FUN_08000cc4(2,0,300000);
      DAT_2000d1f6 = 3;
      DAT_2000d1f4 = 2;
    }
    break;
  case 2:
    if (DAT_2000d170 == '\0') {
      return;
    }
    DAT_2000d1f6 = DAT_2000d1f6 + -1;
    if (DAT_2000d1f6 == 0) {
      DAT_424102a0 = 0;
      DAT_2000d1f6 = 0x50;
      DAT_2000d1f4 = 3;
    }
    break;
  case 3:
    if (DAT_2000d170 == '\0') {
      return;
    }
    DAT_2000d1f6 = DAT_2000d1f6 + -1;
    if (DAT_2000d1f6 == 0) {
      DAT_2000d1f4 = 0;
    }
    break;
  default:
    goto switchD_08001464_default;
  }
  DAT_2000d170 = '\0';
switchD_08001464_default:
  return;
}



// ---- FUN_08001518 @ 08001518

bool FUN_08001518(int param_1)

{
  char cVar1;
  char cVar2;
  bool bVar3;
  ushort uVar4;
  int iVar5;
  uint uVar6;
  undefined4 uVar7;
  ushort uVar8;
  ushort uVar9;
  
  cVar2 = DAT_2000d1f8;
  if (DAT_2000d1f4 != '\0') {
    FUN_08001458();
    return true;
  }
  if (DAT_2000d170 == '\0') {
LAB_08001604:
    if (DAT_2000d1f8 != '\0') goto LAB_0800160c;
    goto LAB_0800167c;
  }
  DAT_2000d170 = DAT_2000d1f4;
  uVar6 = 0;
  bVar3 = false;
  do {
    if (((&DAT_2000d1d4)[uVar6] != '\0') &&
       (cVar1 = (&DAT_2000d1b4)[uVar6], (&DAT_2000d1b4)[uVar6] = cVar1 + -1,
       (char)(cVar1 + -1) == '\0')) {
      (&DAT_2000d1d4)[uVar6] = (&DAT_2000d1d4)[uVar6] + -1;
      (&DAT_2000d1b4)[uVar6] = 0x14;
      DAT_2000d1ac = DAT_2000d1ac ^ 1 << (uVar6 & 0xff);
      bVar3 = true;
    }
    uVar6 = uVar6 + 1;
  } while (uVar6 != 0x20);
  DAT_2000d1fa = DAT_2000d1fa + 1;
  if (99 < DAT_2000d1fa) {
    DAT_2000d19c = ~DAT_2000d19c;
    DAT_2000d1fa = 0;
    bVar3 = true;
  }
  DAT_2000d1fc = DAT_2000d1fc + 1;
  if (0x31 < DAT_2000d1fc) {
    DAT_2000d1b0 = ~DAT_2000d1b0;
    DAT_2000d1fc = 0;
    bVar3 = true;
  }
  DAT_2000d1fe = DAT_2000d1fe + 1;
  if (DAT_2000d1fe == 0x14) {
    DAT_2000d1a8 = 0;
    bVar3 = true;
  }
  else if (DAT_2000d1fe == 100) {
    DAT_2000d1a8 = 0xffffffff;
    DAT_2000d1fe = 0;
    bVar3 = true;
  }
  if (((DAT_2000d1a0 != 0) && (DAT_2000d1a0 = DAT_2000d1a0 + -1, DAT_2000d1a0 == 0)) || (bVar3)) {
    FUN_08001350();
  }
  cVar1 = DAT_2000d1f8;
  if (DAT_2000d1f8 == '\0') {
    if (DAT_2000d200 == '\0') {
      uVar7 = 9;
    }
    else {
      uVar7 = 10;
    }
    FUN_08000d30(2,8,&DAT_2000d14c,uVar7);
    DAT_2000d1f8 = '\x01';
    DAT_2000d200 = cVar1;
    goto LAB_08001604;
  }
LAB_0800160c:
  FUN_08000eac();
  iVar5 = FUN_08001158(2);
  if (iVar5 == 0) {
    if (DAT_2000d1f8 == '\x02') {
      if (DAT_2000d15e == DAT_2000d154) {
        if (-1 < (int)((uint)DAT_2000d15f << 0x1f)) goto LAB_08001742;
LAB_08001688:
        FUN_08000db8(2,8,&DAT_2000d157,0xe);
        DAT_2000d1f8 = '\x02';
        goto LAB_0800169a;
      }
      DAT_2000d1f8 = '\0';
      DAT_2000e0bc = DAT_2000e0bc + 1;
    }
    else {
      if (DAT_2000d1f8 == '\x01') goto LAB_08001688;
LAB_08001742:
      DAT_2000d1f8 = '\0';
    }
LAB_0800167c:
    if (cVar2 != '\x02') goto LAB_0800169a;
  }
  else {
    if (iVar5 == 2) {
      DAT_2000d1f8 = '\0';
      DAT_2000d1f4 = '\0';
      FUN_08001458();
    }
    if ((cVar2 != '\x02') || (DAT_2000d1f8 != '\0')) goto LAB_0800169a;
  }
  if (param_1 != 3) {
    if (DAT_2000d15e == DAT_2000d154) {
      if (-1 < (int)((uint)DAT_2000d15f << 0x1f)) {
        DAT_2000d200 = '\x01';
        if (param_1 == 0) {
          FUN_080112b8();
        }
        else if (param_1 == 1) {
          FUN_080170d4();
        }
        else {
          FUN_08019340(CONCAT11(DAT_2000d161._1_1_,(undefined1)DAT_2000d161));
        }
        iVar5 = 0;
        uVar9 = (ushort)DAT_2000d160;
        uVar8 = 1;
        do {
          uVar4 = DAT_2000d16e;
          if (((uVar9 ^ DAT_2000d16e) & uVar8) == 0) {
            (&DAT_2000d201)[iVar5] = 0;
          }
          else {
            cVar2 = (&DAT_2000d201)[iVar5];
            (&DAT_2000d201)[iVar5] = cVar2 + '\x01';
            if ((char)(cVar2 + '\x01') == '\x03') {
              DAT_2000d16e = uVar4 ^ uVar8;
              (&DAT_2000d201)[iVar5] = 0;
              if (param_1 == 0) {
                FUN_08010f40();
              }
              else if (param_1 == 1) {
                FUN_08017100();
              }
              else {
                FUN_0801934c(iVar5,uVar9 & uVar8);
              }
            }
          }
          iVar5 = iVar5 + 1;
          uVar8 = uVar8 << 1;
        } while (iVar5 != 8);
      }
    }
    else {
      DAT_2000e0bc = DAT_2000e0bc + 1;
    }
  }
LAB_0800169a:
  return DAT_2000d1f8 != '\0';
}



// ---- EXTI2_IRQHandler @ 080017a4

/* WARNING: Removing unreachable block (ram,0x08001796) */

void EXTI2_IRQHandler(void)

{
  dword dVar1;
  uint uVar2;
  
  EXTI_PR = 4;
  if (DAT_2000d2b4 == '\x02') {
    dVar1 = TIM10_CNT;
    if (DAT_2000d2a4 != 0) {
      uVar2 = (uint)DAT_2000d2a8;
      DAT_2000d2a8 = (ushort)dVar1;
      *(ushort *)(DAT_2000d2a4 + DAT_2000d2ac * 2) =
           (ushort)(((dVar1 & 0xffff) - uVar2 & 0x1ffff) >> 1) & 0x7fff;
      DAT_2000d2ac = DAT_2000d2ac + 1;
      if (DAT_2000d2ac == DAT_2000d2b0) {
        DAT_2000d2ac = 0;
      }
    }
    return;
  }
  if (DAT_2000d2b4 == '\x03') {
    DAT_2000d2b5 = DAT_2000d2b5 + '\x01';
    return;
  }
  NVIC_ICER0 = 0x100;
  DAT_2000d2b6 = 0x32;
  if ((((DAT_2000d2b4 != '\0') || (DAT_2000d242 == 0)) || (DAT_2000d2b8 != 0)) ||
     (DAT_2000d2ba != '\0')) {
    return;
  }
  DAT_2000d270 = DAT_2000d274;
  DAT_2000d278 = 1;
  if (((DAT_2000d242 < 2) || (DAT_2000d241 != '\0')) ||
     ((DAT_2000d279 != '\0' && (DAT_2000d27a != '\0')))) {
    return;
  }
  FUN_08011748();
  return;
}



// ---- EXTI15_10_IRQHandler @ 080017fc

/* WARNING: Removing unreachable block (ram,0x08001776) */

void EXTI15_10_IRQHandler(void)

{
  dword dVar1;
  uint uVar2;
  
  EXTI_PR = 0x1000;
  if (DAT_2000d2b4 == '\x02') {
    dVar1 = TIM10_CNT;
    if (DAT_2000d2a4 != 0) {
      uVar2 = (uint)DAT_2000d2a8;
      DAT_2000d2a8 = (ushort)dVar1;
      *(ushort *)(DAT_2000d2a4 + DAT_2000d2ac * 2) =
           (ushort)(((dVar1 & 0xffff) - uVar2 & 0x1ffff) >> 1) | 0x8000;
      DAT_2000d2ac = DAT_2000d2ac + 1;
      if (DAT_2000d2ac == DAT_2000d2b0) {
        DAT_2000d2ac = 0;
      }
    }
    return;
  }
  if (DAT_2000d2b4 == '\x03') {
    DAT_2000d2bb = DAT_2000d2bb + '\x01';
    return;
  }
  NVIC_ICER1 = 0x100;
  DAT_2000d2bc = 0x32;
  if ((((DAT_2000d2b4 != '\0') || (DAT_2000d242 == 0)) || (DAT_2000d2b8 != 0)) ||
     (DAT_2000d2ba == '\0')) {
    return;
  }
  DAT_2000d270 = DAT_2000d274;
  DAT_2000d278 = 1;
  if (((DAT_2000d242 < 2) || (DAT_2000d241 != '\0')) ||
     ((DAT_2000d279 != '\0' && (DAT_2000d27a != '\0')))) {
    return;
  }
  FUN_08011748();
  return;
}



// ---- FUN_08001858 @ 08001858

void FUN_08001858(int param_1,int param_2,int param_3,undefined1 param_4,char param_5,char param_6)

{
  EXTI_IMR = 0x1004;
  EXTI_EMR = 0x1004;
  EXTI_RTSR = 4;
  EXTI_FTSR = 0x1000;
  SYSCFG_EXTICR1 = 0x100;
  SYSCFG_EXTICR4 = 0;
  DAT_2000d2b4 = (char)param_1;
  if (param_1 != 0) {
    DAT_2000d2b8 = 100;
  }
  DAT_2000d2ba = (char)param_3;
  DAT_2000d344 = param_2 != 0;
  DAT_2000d23c = param_2 == 0;
  DAT_2000d240 = param_3 != param_2;
  DAT_2000d2c4 = param_4;
  if (param_5 == '\0') {
    DAT_2000d26f = 6;
  }
  else {
    DAT_2000d26f = 0xc;
  }
  DAT_2000d263 = (char)(0x48 / DAT_2000d26f);
  DAT_2000d244 = 1;
  DAT_2000d27f = param_6 == '\0';
  NVIC_IPR10._0_1_ = 0x10;
  NVIC_ISER1 = 0x100;
  NVIC_IPR2._0_1_ = 0x10;
  NVIC_ISER0 = 0x100;
  return;
}



// ---- FUN_0800192c @ 0800192c

void FUN_0800192c(undefined4 param_1,undefined4 param_2)

{
  DAT_2000d2a4 = param_1;
  DAT_2000d2b0 = param_2;
  DAT_2000d2ac = 0;
  DAT_2000d35c = 0;
  return;
}



// ---- FUN_08001940 @ 08001940

ushort FUN_08001940(void)

{
  ushort uVar1;
  int iVar2;
  
  if (DAT_2000d2ac == DAT_2000d35c) {
    uVar1 = 0;
  }
  else {
    iVar2 = DAT_2000d35c + 1;
    uVar1 = *(ushort *)(DAT_2000d2a4 + DAT_2000d35c * 2);
    DAT_2000d35c = iVar2;
    if (iVar2 == DAT_2000d2b0) {
      DAT_2000d35c = 0;
    }
  }
  return uVar1 & 0x7fff;
}



// ---- FUN_08001974 @ 08001974

undefined * FUN_08001974(int param_1)

{
  undefined *puVar1;
  
  if (param_1 < 0x10) {
    puVar1 = &DAT_20008000 + param_1 * 0x300;
  }
  else {
    puVar1 = (undefined *)0x0;
  }
  return puVar1;
}



// ---- FUN_08001990 @ 08001990

void FUN_08001990(undefined1 param_1,uint param_2)

{
  undefined1 *puVar1;
  int iVar2;
  
  iVar2 = 0;
  do {
    puVar1 = &DAT_08002168 + iVar2;
    iVar2 = iVar2 + 1;
    FUN_080013c8(param_1,*puVar1,param_2 & 1);
    param_2 = param_2 >> 1;
  } while (iVar2 != 4);
  return;
}



// ---- FUN_080019b8 @ 080019b8

void FUN_080019b8(byte *param_1,int param_2,int param_3)

{
  byte *pbVar2;
  byte *pbVar1;
  uint uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  
  for (iVar4 = 0; iVar4 < param_2; iVar4 = iVar4 + 1) {
    uVar3 = 0xffff;
    pbVar2 = param_1;
    do {
      pbVar1 = pbVar2 + 1;
      uVar3 = uVar3 ^ *pbVar2;
      iVar5 = 8;
      do {
        uVar6 = uVar3 & 1;
        uVar3 = uVar3 >> 1;
        if (uVar6 != 0) {
          uVar3 = uVar3 ^ 0x8408;
        }
        iVar5 = iVar5 + -1;
      } while (iVar5 != 0);
      pbVar2 = pbVar1;
    } while (param_1 + 0x400 != pbVar1);
    *(short *)(param_3 + iVar4 * 2) = (short)uVar3;
    param_1 = param_1 + 0x400;
  }
  return;
}



// ---- FUN_080019f8 @ 080019f8

void FUN_080019f8(void)

{
  undefined4 extraout_r1;
  undefined4 uVar1;
  undefined4 *puVar2;
  undefined4 *extraout_r2;
  undefined4 in_r3;
  undefined8 uVar3;
  
  uVar3 = FUN_080007d0();
  uVar1 = (undefined4)((ulonglong)uVar3 >> 0x20);
  puVar2 = &DAT_2000d59c;
  if (9 < (uint)((int)uVar3 - DAT_2000d59c)) {
    DAT_2000d59c = DAT_2000d59c + 10;
    FUN_08001340();
    puVar2 = extraout_r2;
    uVar1 = extraout_r1;
  }
  FUN_08001518(3,uVar1,puVar2,in_r3);
  return;
}



// ---- FUN_08001a20 @ 08001a20

void FUN_08001a20(void)

{
  char cVar1;
  
  FUN_080019f8();
  cVar1 = DAT_42410204;
  if (cVar1 == '\0') {
    return;
  }
  DAT_424102a0 = 1;
  do {
    DAT_42400290 = 0;
  } while( true );
}



// ---- FUN_08001a4c @ 08001a4c

void FUN_08001a4c(undefined1 param_1)

{
  FUN_08001990(0);
  FUN_08001990(2,param_1);
  FUN_08001414(2,0);
  do {
    FUN_08001a20();
  } while( true );
}



// ---- FUN_08001a70 @ 08001a70

void FUN_08001a70(uint param_1,int param_2)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  
  iVar1 = FUN_080007d0();
  uVar3 = 0;
  uVar6 = 0;
  iVar5 = 0;
LAB_08001a86:
  uVar4 = uVar3;
  if (param_2 == 0) goto LAB_08001aba;
  do {
    FUN_080019f8();
    uVar3 = FUN_08001940();
    if (uVar3 == 0) {
LAB_08001ad6:
      uVar3 = uVar4;
      if (param_2 != 0) break;
    }
    else {
      if (uVar4 == 0) goto LAB_08001a86;
      uVar4 = uVar4 + uVar3 & 0xffff;
      if ((DAT_2000d5a0 <= uVar4) && (uVar4 <= DAT_2000d5a2)) {
        uVar6 = uVar6 + 1;
        if (param_1 <= uVar6) {
          return;
        }
        uVar3 = 0;
        iVar5 = 0;
        goto LAB_08001a86;
      }
      iVar5 = iVar5 + 1;
      if (param_2 != 0) {
        if (iVar5 == 4) {
          FUN_08001a4c(6);
          goto LAB_08001ad6;
        }
        uVar3 = 0;
        uVar6 = 0;
        goto LAB_08001a86;
      }
      uVar3 = 0;
      uVar6 = 0;
    }
LAB_08001aba:
    FUN_08001a20();
    uVar4 = uVar3;
  } while( true );
  iVar2 = FUN_080007d0();
  if (0xf9 < (uint)(iVar2 - iVar1)) {
    FUN_08001a4c(5);
    return;
  }
  goto LAB_08001a86;
}



// ---- FUN_08001af4 @ 08001af4

undefined4 FUN_08001af4(uint param_1)

{
  short sVar1;
  int iVar2;
  undefined4 uVar3;
  undefined4 *puVar4;
  undefined4 *extraout_r2;
  uint extraout_r3;
  uint uVar5;
  uint unaff_r5;
  uint uVar6;
  uint uVar7;
  
  puVar4 = &DAT_2000d59c;
  uVar7 = (uint)DAT_2000d5a0;
  if (param_1 < uVar7) {
    iVar2 = 2;
  }
  else if (DAT_2000d5a2 < param_1) {
    iVar2 = 2;
  }
  else {
    iVar2 = 1;
  }
  uVar6 = (uint)DAT_2000d5a4;
  if (param_1 < uVar6) {
    if (iVar2 == 2) {
      unaff_r5 = (uint)DAT_2000d5a6;
      uVar3 = 2;
      if (param_1 <= unaff_r5) goto LAB_08001b32;
LAB_08001b2c:
      while( true ) {
        uVar3 = FUN_08001a4c(5);
        puVar4 = extraout_r2;
        param_1 = extraout_r3;
LAB_08001b32:
        sVar1 = *(short *)(puVar4 + 3);
        if (sVar1 == 0) {
          *(short *)((int)puVar4 + 0xe) = (short)param_1;
          *(undefined2 *)(puVar4 + 3) = 1;
          return uVar3;
        }
        param_1 = param_1 + *(ushort *)((int)puVar4 + 0xe);
        uVar5 = param_1 & 0xffff;
        if ((uVar7 <= uVar5) && (uVar7 = (uint)*(ushort *)((int)puVar4 + 6), uVar5 <= uVar7)) break;
        if ((uVar6 <= uVar5) && (uVar5 <= unaff_r5)) goto LAB_08001b66;
        *(short *)(puVar4 + 3) = sVar1 + 1;
        if (sVar1 != 2) {
          *(ushort *)((int)puVar4 + 0xe) = (short)param_1 + *(ushort *)((int)puVar4 + 0xe);
          return uVar3;
        }
      }
      if (uVar6 <= uVar5) {
        if (unaff_r5 < uVar5) {
          uVar3 = 1;
        }
        else {
          uVar3 = 0;
        }
        goto LAB_08001b76;
      }
    }
  }
  else {
    if (param_1 <= DAT_2000d5a6) {
LAB_08001b66:
      uVar3 = 0;
      goto LAB_08001b76;
    }
    if (iVar2 == 2) goto LAB_08001b2c;
  }
  uVar3 = 1;
LAB_08001b76:
  *(undefined2 *)(puVar4 + 3) = 0;
  return uVar3;
}



// ---- FUN_08001b80 @ 08001b80

void FUN_08001b80(void)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  
  iVar1 = FUN_080007d0();
  iVar4 = 0;
  do {
    FUN_080019f8();
    iVar2 = FUN_08001940();
    if (iVar2 == 0) {
      iVar2 = FUN_080007d0();
      if (99 < (uint)(iVar2 - iVar1)) {
        FUN_08001a4c(5);
        return;
      }
      iVar2 = iVar4;
    }
    else if (iVar4 != 0) {
      uVar3 = FUN_08001af4(iVar2 + iVar4 & 0xffff);
      if (uVar3 < 2) {
        return;
      }
      iVar2 = 0;
    }
    iVar4 = iVar2;
  } while( true );
}



// ---- FUN_08001bbe @ 08001bbe

uint FUN_08001bbe(void)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  
  uVar3 = 0;
  uVar4 = 0;
  do {
    iVar2 = FUN_08001b80();
    uVar1 = uVar4 & 0xff;
    uVar4 = uVar4 + 1;
    uVar3 = uVar3 | iVar2 << uVar1 & 0xffU;
  } while (uVar4 != 8);
  return uVar3;
}



// ---- FUN_08001bd8 @ 08001bd8

void FUN_08001bd8(undefined1 *param_1,int param_2,int param_3,undefined4 param_4)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  undefined1 *puVar6;
  
  iVar1 = FUN_080007d0();
  iVar5 = 0;
LAB_08001bee:
  do {
    FUN_080019f8();
    uVar2 = FUN_08001940();
    if (uVar2 == 0) goto LAB_08001c1a;
    if ((uVar2 & 0x7fff) * 2 < (uint)DAT_2000d5a4) {
      if (iVar5 != 0) {
        do {
          FUN_08001a4c(5);
LAB_08001c1a:
          iVar3 = FUN_080007d0();
        } while (99 < (uint)(iVar3 - iVar1));
        goto LAB_08001bee;
      }
    }
    else {
      if (iVar5 != 0) break;
      iVar5 = 1;
    }
    iVar1 = FUN_080007d0();
  } while( true );
  FUN_080013c8(0,0x25,iVar5);
  iVar1 = FUN_08001bbe();
  puVar6 = param_1 + param_2;
  if (iVar1 == 0x4e) {
    uVar2 = FUN_08001bbe();
    uVar4 = FUN_08001bbe();
    if (uVar2 == (~uVar4 & 0xff)) goto LAB_08001c76;
  }
  else {
    uVar2 = 0;
    for (; param_1 != puVar6; param_1 = param_1 + 1) {
      iVar1 = FUN_08001bbe();
      uVar2 = uVar2 + iVar1 & 0xff;
      *param_1 = (char)iVar1;
    }
    if (param_3 != 0) {
      FUN_08001bbe();
      FUN_08001bbe();
      FUN_08001bbe();
    }
    uVar4 = FUN_08001bbe();
    if (uVar2 == uVar4) goto LAB_08001c7a;
  }
  FUN_08001a4c(7);
  do {
    *param_1 = (char)uVar2;
    param_1 = param_1 + 1;
LAB_08001c76:
  } while (puVar6 != param_1);
LAB_08001c7a:
  FUN_080013c8(0,0x25,0,param_4);
  return;
}



// ---- FUN_08001c9c @ 08001c9c

void FUN_08001c9c(int param_1)

{
  short *psVar1;
  bool bVar2;
  dword dVar3;
  dword dVar4;
  char cVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  uint uVar9;
  int *extraout_r3;
  int *piVar10;
  short *psVar11;
  short *psVar12;
  
  DAT_4240005c = 0;
  DAT_42400058 = 1;
  FUN_080007dc();
  iVar6 = FUN_080007d0();
  do {
    iVar7 = FUN_080007d0();
    if (2 < (uint)(iVar7 - iVar6)) {
      FUN_0800086c();
      iVar6 = iVar6 + 3;
    }
    iVar7 = FUN_08000be4();
  } while (iVar7 == 0);
  FUN_080005e4();
  dVar3 = TIM10_CNT;
  uVar8 = 0;
  do {
    do {
      if (uVar8 == 0x1068) {
        iVar6 = FUN_08001974(0);
        DAT_2000d5ac = (int *)(iVar6 + 0x600);
        DAT_2000d5b0 = iVar6 + 0x200;
        bVar2 = false;
        FUN_0800045c();
        FUN_0800192c(DAT_2000d5b0,0x100);
        FUN_08001858(2,0,0,0,0,0);
        DAT_2000d59c = FUN_080007d0();
        FUN_080013c8(0,0x27,1);
        FUN_080013c8(0,0x26,1);
        iVar6 = FUN_080007d0();
        goto LAB_08001d40;
      }
      dVar4 = TIM10_CNT;
    } while ((dVar4 - ((dVar3 & 0xffff) + uVar8 & 0xffff) & 0xffff) < 0x54);
    uVar8 = uVar8 + 0x54 & 0xffff;
  } while( true );
LAB_08001d40:
  cVar5 = DAT_42410204;
  if (cVar5 == '\0') {
    if (bVar2) {
      iVar7 = FUN_080007d0();
      if (0x32 < (uint)(iVar7 - iVar6)) {
        DAT_2000d5b4 = 0x24c2;
        DAT_2000d5a0 = 0x1b91;
        DAT_2000d5a2 = 0x2df2;
        FUN_08001a70(2000,0);
        FUN_080013c8(0,0x25,1);
        uVar8 = (uint)DAT_2000d5b4 * 6 >> 3;
        DAT_2000d5a0 = (undefined2)uVar8;
        uVar9 = (uint)DAT_2000d5b4 * 0x14000;
        DAT_2000d5a2 = (undefined2)(uVar9 >> 0x10);
        DAT_2000d5a4 = (undefined2)(uVar8 << 1);
        DAT_2000d5a6 = (undefined2)((uVar9 >> 0x10) << 1);
        FUN_08001bd8(DAT_2000d5ac,0x20,0);
        if (*DAT_2000d5ac == 0x47524f4b) {
          if (DAT_2000d5ac[1] == 0x53595320) {
            if (DAT_2000d5ac[2] == 0x204d4554) {
              if (DAT_2000d5ac[3] == 0x454c4946) {
                piVar10 = DAT_2000d5ac;
                if (DAT_2000d5ac[4] != -0xffbccf) {
                  FUN_08001a4c(3);
                  piVar10 = extraout_r3;
                }
                if (param_1 != 0) {
                  if (CONCAT11(*(undefined1 *)((int)piVar10 + 0x16),
                               *(undefined1 *)((int)piVar10 + 0x17)) <=
                      CONCAT11(DAT_000001fc,DAT_000001fd)) {
                    FUN_08001a4c(4);
                  }
                }
                FUN_08000288();
                FUN_08000478(4);
                FUN_08000294();
                psVar12 = (short *)0x0;
                uVar8 = 0;
                iVar6 = 0;
                do {
                  iVar7 = uVar8 * 0xc;
                  FUN_08001a70(0x10,1);
                  if (iVar7 == iVar6) {
                    FUN_080013c8(2,uVar8 & 0xff,1);
                  }
                  FUN_08001bd8(DAT_2000d5ac,0x200,1);
                  if (0x7fff < (int)psVar12) goto LAB_08001efc;
                  FUN_080004b8(psVar12 + 0x10000000,DAT_2000d5ac,0x200);
                  while( true ) {
                    psVar12 = psVar12 + 0x100;
                    iVar6 = iVar6 + 1;
                    iVar7 = iVar7 + 0xc;
                    if (psVar12 == (short *)0x8000) {
                      psVar12 = (short *)&DAT_00010000;
                    }
                    if (iVar7 == iVar6) {
                      FUN_080013c8(2,uVar8 & 0xff,0);
                      FUN_080013c8(0,uVar8 & 0xff,1);
                      uVar8 = uVar8 + 1;
                    }
                    piVar10 = DAT_2000d5ac;
                    if (iVar6 != 0xc0) break;
                    FUN_08001a70(0x10,1);
                    FUN_08001bd8(DAT_2000d5ac,0xc0,0);
                    FUN_080019b8(0x20000000,0x20,piVar10 + 0x30);
                    FUN_080019b8(&app_header,0x40,piVar10 + 0x40);
                    psVar12 = (short *)((int)piVar10 + 0xbe);
                    psVar11 = (short *)((int)piVar10 + -2);
                    while( true ) {
                      psVar1 = psVar11 + 1;
                      if (*psVar1 != psVar11[0x61]) break;
                      psVar11 = psVar1;
                      if (psVar1 == psVar12) {
                        FUN_080013c8(0,0x25,1);
                        FUN_080013c8(0,0x24,1);
                        FUN_08001340();
                        iVar6 = FUN_080007d0();
                        do {
                          FUN_08001518(3);
                          iVar7 = FUN_080007d0();
                        } while ((uint)(iVar7 - iVar6) < 4);
                        do {
                          iVar6 = FUN_080019f8();
                        } while (iVar6 != 0);
                        FUN_08000288();
                        if (DAT_2000cf00 == 0) {
                          return;
                        }
                    /* WARNING: Could not recover jumptable at 0x080004a6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
                        (*(code *)(DAT_2000cf00 + 8))(&DAT_424002ac);
                        return;
                      }
                    }
                    FUN_08001a4c(8);
LAB_08001efc:
                    FUN_08000288();
                    FUN_08000486(psVar12,DAT_2000d5ac,0x100);
                    FUN_08000294();
                  }
                } while( true );
              }
            }
          }
        }
        FUN_08001a4c(2);
        goto LAB_08001df6;
      }
    }
    else {
      iVar6 = FUN_080007d0();
      bVar2 = true;
    }
  }
  else {
LAB_08001df6:
    bVar2 = false;
  }
  FUN_080019f8();
  goto LAB_08001d40;
}



// ---- FUN_08001f84 @ 08001f84

void FUN_08001f84(void)

{
  dword dVar1;
  
  dVar1 = RCC_APB1ENR;
  RCC_APB1ENR = dVar1 | 0x10000000;
  dVar1 = RCC_APB1ENR;
  dVar1 = PWR_CR;
  PWR_CR = dVar1 & 0xffff3fff | 0x8000;
  dVar1 = PWR_CR;
  dVar1 = RCC_CR;
  RCC_CR = dVar1 | 1;
  do {
    dVar1 = RCC_CR;
  } while (-1 < (int)(dVar1 << 0x1e));
  dVar1 = RCC_CFGR;
  RCC_CFGR = dVar1 & 0xfffffffc;
  dVar1 = RCC_CFGR;
  RCC_CFGR = dVar1;
  do {
    dVar1 = RCC_CFGR;
  } while ((dVar1 & 0xc) != 0);
  dVar1 = RCC_CR;
  RCC_CR = dVar1 & 0xf9;
  RCC_CFGR = 0;
  dVar1 = RCC_CR;
  RCC_CR = dVar1 | 0x10000;
  do {
    dVar1 = RCC_CR;
  } while (-1 < (int)(dVar1 << 0xe));
  RCC_PLLCFGR = 0x6413608;
  DAT_42470060 = 1;
  do {
    dVar1 = PWR_CSR;
  } while (-1 < (int)(dVar1 << 0x11));
  do {
    dVar1 = RCC_CR;
  } while (-1 < (int)(dVar1 << 6));
  RCC_PLLI2SCFGR = 0x40002000;
  DAT_42470068 = 1;
  do {
    dVar1 = RCC_CR;
  } while (-1 < (int)(dVar1 << 4));
  RCC_CFGR = 0x4d1000;
  FLASH_ACR = 2;
  dVar1 = RCC_CFGR;
  RCC_CFGR = dVar1 | 2;
  do {
    dVar1 = RCC_CFGR;
  } while ((dVar1 & 0xc) != 8);
  dVar1 = RCC_AHB1RSTR;
  RCC_AHB1RSTR = dVar1 | 0x60100f;
  RCC_AHB1RSTR = 0;
  dVar1 = RCC_APB1RSTR;
  RCC_APB1RSTR = dVar1 | 0x80400f;
  RCC_APB1RSTR = 0;
  dVar1 = RCC_APB2RSTR;
  RCC_APB2RSTR = dVar1 | 0x74111;
  RCC_APB2RSTR = 0;
  dVar1 = RCC_APB1ENR;
  RCC_APB1ENR = dVar1 | 0x10000000;
  dVar1 = RCC_AHB1ENR;
  RCC_AHB1ENR = dVar1 | 0x60100f;
  dVar1 = RCC_APB1ENR;
  RCC_APB1ENR = dVar1 | 0x80400f;
  dVar1 = RCC_APB2ENR;
  RCC_APB2ENR = dVar1 | 0x74111;
  return;
}



// ---- DMA1_Stream4_IRQHandler @ 08010010

void DMA1_Stream4_IRQHandler(void)

{
  dword dVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  uint *puVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  
  iVar4 = DAT_2000bc18;
  uVar3 = DAT_2000bc14;
  uVar7 = DAT_2000bc04;
  dVar1 = DMA1_HISR;
  DMA1_HIFCR = dVar1;
  if (DAT_2000bc18 == 0) {
    puVar5 = &DAT_2000be20;
    iVar4 = 0x10;
    uVar6 = DAT_2000bc04;
    do {
      *puVar5 = *(uint *)(&DAT_2000bd20 + uVar6) >> 0x10 | *(uint *)(&DAT_2000bd20 + uVar6) << 0x10;
      uVar6 = uVar6 + 8;
      puVar5 = puVar5 + 1;
      iVar4 = iVar4 + -1;
    } while (iVar4 != 0);
    puVar5 = &DAT_2000be60;
    FUN_08016040(&DAT_2000be60,&DAT_2000be20,0x10);
    iVar4 = 0x20;
    do {
      *(uint *)(&DAT_2000bc20 + uVar7) = *puVar5 >> 0x10 | *puVar5 << 0x10;
      puVar5 = puVar5 + 1;
      uVar7 = uVar7 + 4;
      iVar4 = iVar4 + -1;
      DAT_2000bc14 = uVar3;
    } while (iVar4 != 0);
  }
  else {
    iVar8 = 0x10;
    do {
      iVar2 = (DAT_2000bc08 >> 0x18) * 2;
      iVar2 = (int)*(short *)(&DAT_0801022c + iVar2) +
              (int)((ulonglong)
                    ((longlong)(int)(DAT_2000bc08 & 0xffffff) *
                    (longlong)
                    (((int)*(short *)(&LAB_0801022e + iVar2) -
                     (int)*(short *)(&DAT_0801022c + iVar2)) * 0x100)) >> 0x20);
      uVar3 = DAT_2000bc0c * iVar2;
      uVar6 = DAT_2000bc10 * iVar2;
      *(uint *)(&DAT_2000bc20 + uVar7) = uVar3 >> 0x10 | uVar3 * 0x10000;
      *(uint *)(&DAT_2000bc24 + uVar7) = uVar6 >> 0x10 | uVar6 * 0x10000;
      uVar7 = uVar7 + 8;
      *(short *)(&DAT_2000bee0 + DAT_2000bc14) = (short)(uVar3 >> 0x10);
      DAT_2000bc14 = DAT_2000bc14 + 2;
      DAT_2000bc08 = DAT_2000bc08 + iVar4;
      iVar8 = iVar8 + -1;
    } while (iVar8 != 0);
  }
  DAT_2000bc04 = uVar7 & 0xff;
  DAT_2000bc14 = DAT_2000bc14 & 0xfff;
  return;
}



// ---- FUN_08010102 @ 08010102

undefined * FUN_08010102(void)

{
  return &DAT_2000bc20;
}



// ---- FUN_08010106 @ 08010106

undefined * FUN_08010106(void)

{
  return &DAT_2000bd20;
}



// ---- FUN_0801010a @ 0801010a

undefined4 FUN_0801010a(void)

{
  return 0x100;
}



// ---- FUN_08010110 @ 08010110

void FUN_08010110(undefined4 param_1,undefined4 param_2)

{
  DAT_2000bc0c = param_1;
  DAT_2000bc10 = param_2;
  return;
}



// ---- FUN_08010118 @ 08010118

void FUN_08010118(undefined4 param_1)

{
  DAT_2000bc18 = param_1;
  return;
}



// ---- TIM1_BRK_TIM9_IRQHandler @ 080101e4

uint TIM1_BRK_TIM9_IRQHandler(void)

{
  uint uVar1;
  
  DAT_42280200 = 0;
  DAT_2000cee4 = DAT_2000cee4 + DAT_2000cee8;
  uVar1 = ((DAT_2000cee4 ^ (int)DAT_2000cee4 >> 0x1f) + ((int)DAT_2000cee4 >> 0x1f) >> 4) +
          (DAT_2000ceec & 0xffff);
  DAT_2000ceec = uVar1 >> 0x10;
  return uVar1 & 0xffff;
}



// ---- FUN_08010430 @ 08010430

uint FUN_08010430(int param_1,int param_2,uint param_3)

{
  return (int)((ulonglong)((longlong)param_1 * (longlong)param_2) >> 0x20) <<
         (0x20 - param_3 & 0xff) | (uint)((longlong)param_1 * (longlong)param_2) >> (param_3 & 0xff)
  ;
}



// ---- FUN_08010448 @ 08010448

void FUN_08010448(void)

{
  DAT_2000cf04 = 0;
  return;
}



// ---- FUN_080104a4 @ 080104a4

void FUN_080104a4(int param_1,int param_2)

{
  if (param_1 < 4) {
    *(&PTR_DAT_0801a75c)[param_1] = param_2 != 0;
  }
  return;
}



// ---- FUN_080104bc @ 080104bc

void FUN_080104bc(void)

{
  DAT_42400044 = 0;
  DAT_42400040 = 1;
  DAT_4241004c = 0;
  DAT_42410048 = 1;
  DAT_42410038 = 0;
  return;
}



// ---- FUN_080104e8 @ 080104e8

void FUN_080104e8(void)

{
  DAT_42400040 = 0;
  DAT_42400044 = 1;
  DAT_42410048 = 0;
  DAT_4241004c = 1;
  DAT_42410038 = 1;
  return;
}



// ---- FUN_08010514 @ 08010514

void FUN_08010514(void)

{
  DAT_42410048 = 0;
  DAT_42410038 = 0;
  return;
}



// ---- FUN_08010524 @ 08010524

void FUN_08010524(void)

{
  DAT_42410048 = 1;
  DAT_42410038 = 1;
  return;
}



// ---- FUN_08010534 @ 08010534

void FUN_08010534(void)

{
  uint uVar1;
  undefined1 *puVar2;
  byte bVar3;
  uint uVar4;
  bool bVar5;
  
  DAT_2000cf15 = DAT_2000cf15 + 1;
  uVar4 = DAT_2000cf15 & 7;
  if ((DAT_2000cf15 & 7) == 0) {
    do {
      if ((&DAT_2000cf16)[uVar4] != '\0') {
        bVar3 = (&DAT_2000cf16)[uVar4] - 1;
        (&DAT_2000cf16)[uVar4] = bVar3;
        (&DAT_2000cf22)[uVar4] =
             (&DAT_2000cf19)[uVar4] -
             (char)((int)((uint)bVar3 *
                         ((uint)(byte)(&DAT_2000cf19)[uVar4] - (uint)(byte)(&DAT_2000cf1c)[uVar4]))
                   / (int)(uint)(byte)(&DAT_2000cf1f)[uVar4]);
      }
      uVar1 = (uint)(byte)(&DAT_2000cf22)[uVar4];
      bVar5 = ((int)(uint)DAT_2000cf25 >> (uVar4 & 0xff)) << 0x1f < 0;
      if (bVar5) {
        uVar1 = ~uVar1;
      }
      if (bVar5) {
        uVar1 = uVar1 & 0xff;
      }
      if (((int)(uint)DAT_2000cf26 >> (uVar4 & 0xff)) << 0x1f < 0) {
        uVar1 = ~uVar1 & 0xff;
      }
      if (uVar4 == 2) {
        DAT_424002bc = uVar1 == 0xff;
      }
      else {
        FUN_08010764((&DAT_0801a76c)[uVar4],((int)(short)uVar1 * (int)(short)uVar1 & 0x3fffffU) >> 6
                    );
      }
      uVar4 = uVar4 + 1;
    } while (uVar4 != 3);
  }
  if (DAT_2000cf07 != '\0') {
    DAT_2000cf07 = DAT_2000cf07 + -1;
  }
  if ((DAT_2000cf07 == '\0') && (DAT_2000cf05 != DAT_2000cf06)) {
    DAT_2000cf05 = DAT_2000cf06;
    if (DAT_2000cf06 == '\0') {
      DAT_42408294 = 0;
      DAT_42408290 = 0;
      DAT_42418288 = 0;
      DAT_424102b0 = 0;
    }
    else {
      uVar4 = (uint)DAT_2000cf04;
      DAT_42408294 = 1;
      if (-1 < (int)(uVar4 << 0x1f)) {
        DAT_42408290 = 1;
      }
      if (uVar4 == (uVar4 / 3) * 3) {
        DAT_42418288 = 1;
      }
      puVar2 = (undefined1 *)(uVar4 << 0x1e);
      bVar5 = puVar2 == (undefined1 *)0x0;
      if (bVar5) {
        puVar2 = &DAT_424102b0;
      }
      DAT_2000cf04 = (byte)(uVar4 + 1);
      if (bVar5) {
        *puVar2 = 1;
      }
      if ((uVar4 + 1 & 0xff) == 0xc) {
        DAT_2000cf04 = 0;
      }
    }
    DAT_2000cf07 = '\n';
  }
  return;
}



// ---- FUN_08010658 @ 08010658

void FUN_08010658(int param_1,uint param_2,int param_3)

{
  byte bVar1;
  
  if (((int)param_2 < 3) && (param_1 < 4)) {
    bVar1 = (byte)(1 << (param_2 & 0xff));
    if (param_3 == 0) {
      (&DAT_2000cf25)[param_1] = (&DAT_2000cf25)[param_1] & ~bVar1;
    }
    else {
      (&DAT_2000cf25)[param_1] = (&DAT_2000cf25)[param_1] | bVar1;
    }
  }
  return;
}



// ---- FUN_0801068c @ 0801068c

void FUN_0801068c(int param_1,undefined1 param_2,int param_3)

{
  if (param_1 < 3) {
    if (param_3 == 0) {
      (&DAT_2000cf16)[param_1] = 0;
      (&DAT_2000cf22)[param_1] = param_2;
      return;
    }
    (&DAT_2000cf1c)[param_1] = (&DAT_2000cf22)[param_1];
    (&DAT_2000cf19)[param_1] = param_2;
    (&DAT_2000cf1f)[param_1] = (char)param_3;
    (&DAT_2000cf16)[param_1] = (char)param_3;
  }
  return;
}



// ---- FUN_080106ac @ 080106ac

void FUN_080106ac(void)

{
  dword dVar1;
  
  dVar1 = TIM11_DIER;
  TIM11_DIER = dVar1 | 1;
  dVar1 = TIM11_CR1;
  TIM11_CR1 = dVar1 | 5;
  NVIC_IPR6._2_1_ = 0x80;
  NVIC_ISER0 = 0x4000000;
  return;
}



// ---- TIM1_TRG_COM_TIM11_IRQHandler @ 080106d8

void TIM1_TRG_COM_TIM11_IRQHandler(void)

{
  byte bVar1;
  
  TIM11_SR = 0xfffe;
  bVar1 = DAT_2000cf2c ^ 1;
  if (DAT_2000cf2c == 1) {
    DAT_2000cf30 = DAT_2000cf30 + 1;
    DAT_2000cf2c = bVar1;
    if ((DAT_2000cf30 & 3) == 0) {
      FUN_08001340();
    }
  }
  else {
    DAT_2000cf2c = bVar1;
    FUN_08015b94();
  }
  FUN_0800086c();
  FUN_08010534();
  FUN_08011ab4();
  FUN_08016b68();
  if (DAT_2000cf34 != 0) {
    DAT_2000cf34 = DAT_2000cf34 + -1;
  }
  if (DAT_2000cf38 != 0) {
    DAT_2000cf38 = DAT_2000cf38 + -1;
  }
  return;
}



// ---- FUN_08010730 @ 08010730

void FUN_08010730(undefined1 *param_1,undefined4 param_2)

{
  undefined1 *puVar1;
  
  puVar1 = param_1;
  if ((int)param_1 < 2) {
    puVar1 = &DAT_2000cf2c + (int)param_1 * 4;
  }
  if ((int)param_1 < 2) {
    *(undefined4 *)(puVar1 + 8) = param_2;
  }
  return;
}



// ---- FUN_08010744 @ 08010744

undefined4 FUN_08010744(int param_1)

{
  undefined4 uVar1;
  
  if (param_1 < 2) {
    uVar1 = (&DAT_2000cf34)[param_1];
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}



// ---- FUN_08010758 @ 08010758

undefined4 FUN_08010758(void)

{
  return DAT_2000cf30;
}



// ---- FUN_08010764 @ 08010764

void FUN_08010764(int param_1,uint param_2)

{
  if (param_1 < 0xf) {
    if (0x3fe < param_2) {
      param_2 = 0x3ff;
    }
    *(uint *)(&PTR_TIM2_CCR3_0801a770)[param_1] = param_2;
  }
  return;
}



// ---- FUN_08010780 @ 08010780

void FUN_08010780(int param_1,undefined4 param_2,undefined4 param_3)

{
  if (param_1 == 0) {
    FUN_08010764();
    FUN_08010764(1,param_3);
    return;
  }
  FUN_08010764(2);
  FUN_08010764(3,param_3);
  return;
}



// ---- FUN_080107a8 @ 080107a8

/* WARNING: Possible PIC construction at 0x08010948: Changing call to branch */

void FUN_080107a8(void)

{
  ushort *puVar1;
  ushort *puVar2;
  byte bVar3;
  bool bVar4;
  char cVar5;
  char cVar6;
  int iVar7;
  uint uVar8;
  undefined4 uVar9;
  uint uVar10;
  int iVar11;
  undefined *puVar12;
  
  cVar5 = DAT_2000d0fc;
  if (DAT_2000d0fc != '\0') {
    iVar11 = 0;
    DAT_2000d0fc = '\0';
LAB_080107c6:
    do {
      uVar10 = (uint)(ushort)(&DAT_2000d0ca)[iVar11];
      if (iVar11 != 0x10) {
        if (0xfef < uVar10) {
          uVar10 = 0xff0;
        }
        if (uVar10 < 0x10) {
          uVar10 = 0x10;
        }
        uVar10 = (uVar10 * 0xfff - 0xfff0) / 0xfe0;
      }
      if ((ushort)(&DAT_2000d05c)[iVar11] != uVar10) {
        bVar3 = (&DAT_0801a7c2)[iVar11];
        (&DAT_2000d05c)[iVar11] = (ushort)uVar10;
        if (bVar3 == 9) {
          iVar7 = FUN_0801157c();
          if (iVar7 == 0) {
LAB_08010814:
            uVar10 = uVar10 >> 2;
            if ((ushort)(&DAT_2000d080)[iVar11] != uVar10) {
              (&DAT_2000d080)[iVar11] = (short)uVar10;
              FUN_080140d8(bVar3,uVar10,1);
              FUN_08015ba8();
            }
          }
          else {
            if (uVar10 < 0x780) {
              uVar9 = 0;
              uVar10 = (uVar10 * 100) / 0x780 - 100;
            }
            else if (uVar10 < 0x880) {
              uVar10 = 0;
              uVar9 = 0xff;
            }
            else {
              uVar10 = (uVar10 * 100 - 0x3519c) / 0x780;
              if (uVar10 == 0) {
                uVar9 = 0xff;
              }
              else {
                uVar9 = 0;
              }
            }
            FUN_0801068c(1,uVar9,0);
            FUN_08013180(uVar10);
            FUN_08015ba8();
          }
        }
        else {
          if (bVar3 < 10) goto LAB_08010814;
          switch(iVar11) {
          case 1:
            if ((uint)DAT_2000d082 == uVar10 >> 2) {
LAB_0801093e:
              iVar11 = iVar11 + 1;
              goto LAB_080107c6;
            }
            DAT_2000d082 = (ushort)(uVar10 >> 2);
            FUN_0801443c();
            break;
          case 2:
            if ((uint)uRam2000d084 == uVar10 >> 2) goto LAB_0801093e;
            uRam2000d084 = (ushort)(uVar10 >> 2);
            FUN_08011b10();
            FUN_08015ba8();
            break;
          case 4:
            iVar7 = FUN_08011570();
            if (iVar7 == 0) {
              puVar12 = &UNK_0801a7d4;
              iVar7 = 0;
              while (uVar8 = (uint)*(ushort *)(puVar12 + 2) + (uint)*(ushort *)(puVar12 + 4),
                    uVar8 < uVar10) {
                puVar1 = (ushort *)(puVar12 + 8);
                puVar2 = (ushort *)(puVar12 + 10);
                puVar12 = puVar12 + 6;
                if (uVar10 < (uint)*puVar1 - (uint)*puVar2) {
                  uVar10 = (((uint)*(ushort *)(&UNK_0801a7d4 + (iVar7 + 1) * 6) -
                            (uint)*(ushort *)(&UNK_0801a7d4 + iVar7 * 6)) * (uVar10 - uVar8)) /
                           (((uint)*puVar1 - (uint)*puVar2) - uVar8) +
                           (uint)*(ushort *)(&UNK_0801a7d4 + iVar7 * 6);
                  cVar6 = '\0';
                  goto code_r0x0801098a;
                }
                iVar7 = iVar7 + 1;
              }
              uVar10 = (uint)*(ushort *)(&UNK_0801a7d4 + iVar7 * 6);
              cVar6 = cVar5;
code_r0x0801098a:
              uVar10 = uVar10 - 0x100 >> 2;
              if (uRam2000d088 == uVar10) goto LAB_0801093e;
              uRam2000d088 = (ushort)uVar10;
              func_0x08014448(cVar6);
              FUN_080140d8(0,uVar10,1);
              FUN_08015ba8();
            }
            else {
              if (uVar10 < 0x800) {
                uVar10 = (uVar10 >> 4) - 0x80;
              }
              else {
                uVar10 = (uVar10 - 0x800 & 0x1ffffff) >> 4;
              }
              if (DAT_2000d0fd == '\0') {
                DAT_2000d0fd = 1;
                bVar4 = true;
                goto LAB_0801448c;
              }
              if ((int)sRam2000d0fe == uVar10) goto LAB_0801093e;
              sRam2000d0fe = (short)uVar10;
              iVar7 = (int)sRam2000d0fe;
              func_0x08014448(uVar10 == 0);
              func_0x08012d88(iVar7);
              FUN_08015ba8();
            }
            break;
          case 9:
            if ((uint)uRam2000d092 == uVar10 >> 2) goto LAB_0801093e;
            uRam2000d092 = (ushort)(uVar10 >> 2);
            func_0x08011bf8();
            break;
          case 0x10:
            if (uRam2000d0a0 == uVar10) goto LAB_0801093e;
            uRam2000d0a0 = (ushort)uVar10;
            FUN_08013224();
            break;
          case 0x11:
            uVar8 = (uVar10 * 0x300) / 0xfff + 0x100;
            if (uRam2000d0a2 == uVar8) goto LAB_08010860;
            uRam2000d0a2 = (ushort)uVar8;
            FUN_080132b4();
            FUN_080144b4((uVar10 & 0xfff) >> 4);
          }
        }
      }
      iVar11 = iVar11 + 1;
    } while (iVar11 != 0x12);
LAB_08010860:
    if ((DAT_2000d0fd != '\0') && (iVar11 = FUN_08011570(), iVar11 == 0)) {
      DAT_2000d0fd = 0;
      bVar4 = false;
LAB_0801448c:
      if (DAT_2000d576 == '\0') {
        if (bVar4) {
          DAT_2000d576 = 1;
          FUN_0801068c(0,0);
          return;
        }
      }
      else if (!bVar4) {
        DAT_2000d576 = 0;
        FUN_08014024();
        return;
      }
      return;
    }
  }
  return;
}



// ---- FUN_08010a80 @ 08010a80

void FUN_08010a80(void)

{
  uint uVar1;
  dword dVar2;
  
  SPI2_I2SPR = 0x202;
  SPI2_I2SCFGR = 0xa1a;
  SPI2_CR2 = 2;
  DMA1_S4CR = 0x32d58;
  uVar1 = FUN_0801010a();
  DMA1_S4NDTR = uVar1 >> 1;
  DMA1_S4PAR = 0x4000380c;
  dVar2 = FUN_08010102();
  DMA1_S4M0AR = dVar2;
  I2S2ext_I2SCFGR = 0x91a;
  I2S2ext_CR2 = 1;
  DMA1_S3CR = 0x6032d18;
  uVar1 = FUN_0801010a();
  DMA1_S3NDTR = uVar1 >> 1;
  DMA1_S3PAR = 0x4000340c;
  dVar2 = FUN_08010106();
  DMA1_S3M0AR = dVar2;
  NVIC_IPR3._3_1_ = 0x30;
  NVIC_ISER0 = 0x8000;
  DMA1_S4CR = 0x32d59;
  DMA1_S3CR = 0x6032d19;
  I2S2ext_I2SCFGR = 0xd1a;
  SPI2_I2SCFGR = 0xe1a;
  return;
}



// ---- FUN_08010b20 @ 08010b20

void FUN_08010b20(void)

{
  DAT_42410294 = 0;
  NVIC_ICER0 = 0x8000;
  return;
}



// ---- FUN_08010b3c @ 08010b3c

void FUN_08010b3c(void)

{
  return;
}



// ---- FUN_08010b5c @ 08010b5c

void FUN_08010b5c(void)

{
  FUN_080004e8(&DAT_2000d174,0x28);
  FUN_08001350();
  return;
}



// ---- FUN_08010b84 @ 08010b84

bool FUN_08010b84(int param_1)

{
  if ((param_1 == 0) || (param_1 == 0x13)) {
    return true;
  }
  return param_1 - 0x27U < 2;
}



// ---- FUN_08010b9a @ 08010b9a

uint FUN_08010b9a(byte *param_1,uint param_2,uint param_3)

{
  byte bVar1;
  byte *pbVar2;
  uint uVar3;
  
  if (param_2 == 0) {
    uVar3 = 0;
  }
  else {
    pbVar2 = param_1;
    do {
      uVar3 = (int)pbVar2 - (int)param_1 & 0xff;
      if (param_2 <= uVar3) {
        if (param_2 == uVar3) {
          return uVar3;
        }
        goto LAB_08010bc4;
      }
      bVar1 = *pbVar2;
      pbVar2 = pbVar2 + 1;
    } while (param_3 != bVar1);
    pbVar2 = param_1 + uVar3;
    do {
      uVar3 = uVar3 + 1 & 0xff;
      *pbVar2 = pbVar2[1];
      pbVar2 = pbVar2 + 1;
    } while (uVar3 < param_2);
LAB_08010bc4:
    uVar3 = param_2 - 1 & 0xff;
  }
  return uVar3;
}



// ---- FUN_08010bd0 @ 08010bd0

void FUN_08010bd0(void)

{
  if ((-1 < DAT_2000d20c) && ((DAT_2000d20d == '$' || (DAT_2000d20d == '\'')))) {
    DAT_2000d20e = FUN_08010b9a(&DAT_2000d20f,DAT_2000d20e,0x13);
  }
  return;
}



// ---- FUN_08010bfc @ 08010bfc

uint FUN_08010bfc(uint param_1)

{
  undefined1 uVar1;
  uint uVar2;
  int iVar3;
  undefined4 extraout_r3;
  
  uVar1 = DAT_2000d20d;
  uVar2 = 0;
  if (DAT_2000d213 != 0) {
    uVar2 = (uint)(&DAT_2000d213)[DAT_2000d213];
  }
  if (param_1 == 0xff) {
    if (DAT_2000d20e == 0) {
      param_1 = uVar2;
    }
    else {
      param_1 = (uint)(&DAT_2000d20e)[DAT_2000d20e];
    }
  }
  if ((DAT_2000d20c < '\0') && (param_1 == 0x14)) {
    DAT_2000d20d = 0x24;
    param_1 = 0x24;
  }
  else {
    DAT_2000d20d = (undefined1)param_1;
    if (param_1 == 0x13) goto LAB_08010c36;
  }
  uVar2 = param_1;
  param_1 = uVar2;
LAB_08010c36:
  FUN_08012b80(uVar2);
  iVar3 = FUN_08010b84(uVar1);
  if ((iVar3 == 0) && (iVar3 = FUN_08010b84(param_1), iVar3 != 0)) {
    FUN_08001414(extraout_r3,1,DAT_2000d21c);
  }
  return param_1;
}



// ---- FUN_08010c60 @ 08010c60

void FUN_08010c60(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  uint uVar2;
  
  uVar2 = param_1 - 0x13;
  if ((uVar2 < 2) || (param_1 == 0x27)) {
    iVar1 = FUN_08010b9a(&DAT_2000d20f,DAT_2000d20e,param_1,uVar2,param_4);
    DAT_2000d20e = (char)iVar1 + '\x01';
    (&DAT_2000d20f)[iVar1] = (char)param_1;
  }
  else {
    iVar1 = FUN_08010b9a(&DAT_2000d214,DAT_2000d213,param_1,uVar2,param_4);
    DAT_2000d213 = (char)iVar1 + '\x01';
    (&DAT_2000d214)[iVar1] = (char)param_1;
  }
  iVar1 = FUN_08010bfc(param_1);
  if (iVar1 == 0x28) {
    DAT_2000d21e = 1;
  }
  return;
}



// ---- FUN_08010cb0 @ 08010cb0

void FUN_08010cb0(int param_1)

{
  if ((param_1 - 0x13U < 2) || (param_1 == 0x27)) {
    DAT_2000d20e = FUN_08010b9a(&DAT_2000d20f,DAT_2000d20e,param_1);
    if (param_1 == 0x27) {
      FUN_080013c8(0,0x25);
      if (-1 < DAT_2000d20c) {
        FUN_080013c8(0,0x27);
      }
    }
  }
  else {
    DAT_2000d213 = FUN_08010b9a(&DAT_2000d214,DAT_2000d213,param_1);
  }
  FUN_08010bfc(0xff);
  return;
}



// ---- FUN_08010d20 @ 08010d20

void FUN_08010d20(void)

{
  ushort uVar1;
  int iVar2;
  
  iVar2 = FUN_08010b84(DAT_2000d20d);
  if (iVar2 == 0) {
    return;
  }
  uVar1 = FUN_08012b6c();
  FUN_08001414(0,0,DAT_2000d21c ^ uVar1);
  return;
}



// ---- FUN_08010d48 @ 08010d48

void FUN_08010d48(void)

{
  undefined4 uVar1;
  
  if (DAT_2000d20d == '(') {
    FUN_080135c4();
    FUN_080013c8(0,0x25);
    FUN_080013c8(0,0x24);
  }
  uVar1 = FUN_08010b9a(&DAT_2000d214,DAT_2000d213,0x27);
  uVar1 = FUN_08010b9a(&DAT_2000d214,uVar1,0x26);
  uVar1 = FUN_08010b9a(&DAT_2000d214,uVar1,0x28);
  uVar1 = FUN_08010b9a(&DAT_2000d214,uVar1,0x29);
  uVar1 = FUN_08010b9a(&DAT_2000d214,uVar1,0x2a);
  DAT_2000d213 = FUN_08010b9a(&DAT_2000d214,uVar1,0x2b);
  FUN_080013c8(3,0x24,0);
  FUN_080013c8(3,0x25,0);
  FUN_080013c8(3,0x27,0);
  FUN_080013c8(3,0);
  FUN_080013c8(3,1,0);
  FUN_080013c8(3,2,0);
  FUN_08013714(0);
  DAT_2000d21f = 0;
  FUN_08010d20();
  return;
}



// ---- FUN_08010e00 @ 08010e00

void FUN_08010e00(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  byte bVar2;
  
  if (param_1 != 0) {
    if (DAT_2000d20d == '$') {
      FUN_080013c8(3,0x26,0);
      FUN_080013c8(3,0x27,0);
      if (-1 < (char)DAT_2000d20c) {
        FUN_08010cb0(0x13);
      }
      FUN_08010cb0(0x14);
    }
    DAT_2000d20c = DAT_2000d20c | 0x40;
    FUN_080013c8(0,0x26,1);
    if ((char)DAT_2000d20c < '\0') {
      FUN_08010d48();
    }
    FUN_08010bd0();
    FUN_08010c60(0x14);
    iVar1 = FUN_08010c60(0x14);
    if (iVar1 == 0x24) {
      DAT_2000d220 = '\0';
    }
    return;
  }
  bVar2 = DAT_2000d20c & 0x40;
  if ((DAT_2000d20c & 0x40) == 0) {
    if (DAT_2000d20d != '$') {
      return;
    }
    FUN_080013c8(3,0x26,bVar2);
    FUN_080013c8(3,0x27,bVar2);
    if (-1 < (char)DAT_2000d20c) {
      FUN_08010cb0(0x13);
    }
  }
  else {
    DAT_2000d20c = DAT_2000d20c & 0xbf;
    FUN_080013c8(0,0x26,0);
    if (DAT_2000d20d == '$') {
      FUN_08010bd0();
      FUN_080013c8(0,0x27,0);
    }
    if (((DAT_2000d220 == '\0') && (param_2 == 0)) && (DAT_2000d20d == '$')) {
      FUN_080013c8(3,0x26,1);
      FUN_080013c8(3,0x27,1,param_4);
      return;
    }
  }
  FUN_08010cb0(0x14);
  return;
}



// ---- FUN_08010ef4 @ 08010ef4

void FUN_08010ef4(undefined4 param_1,undefined4 param_2,byte param_3,undefined4 param_4)

{
  bool bVar1;
  
  FUN_08010d48();
  FUN_08010e00(0,1);
  DAT_2000d21f = DAT_2000d21f ^ param_3;
  bVar1 = (DAT_2000d21f & param_3) == 0;
  if (bVar1) {
    FUN_08010cb0(param_2);
  }
  else {
    FUN_08010c60();
  }
  bVar1 = !bVar1;
  FUN_080013c8(3,0x27,bVar1);
  FUN_080013c8(3,param_1,bVar1,param_4);
  return;
}



// ---- FUN_08010f40 @ 08010f40

void FUN_08010f40(undefined4 param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 uVar3;
  bool bVar4;
  
  FUN_08015ba8();
  if (param_2 == 0) {
    switch(param_1) {
    case 4:
      if (DAT_2000d20d != '(') {
        return;
      }
      bVar4 = false;
      uVar3 = 0x24;
      uVar1 = 0;
      break;
    case 5:
      if (DAT_2000d20d == '(') {
        FUN_080013c8(0,0x25);
        FUN_08013714(0);
      }
      if (DAT_2000d20d == '\'') {
        FUN_08010bd0();
        FUN_08010cb0(0x27);
        DAT_2000d21f = DAT_2000d21f & 0xdf;
        FUN_08013714(0);
        return;
      }
      return;
    case 6:
      uVar1 = 0;
LAB_08010fd4:
      FUN_08010e00(uVar1,0);
      return;
    case 7:
      if ((DAT_2000d20d == '(') && (DAT_2000d21e == '\0')) {
        FUN_08010d48();
      }
      DAT_2000d21e = 0;
      if (-1 < (int)((uint)DAT_2000d20c << 0x18)) {
        DAT_2000d21e = 0;
        return;
      }
      DAT_2000d20c = DAT_2000d20c & 0x7f;
      if (DAT_2000d20d == '$') {
        DAT_2000d21e = 0;
        return;
      }
      if (DAT_2000d20d == '\'') {
        DAT_2000d21e = 0;
        return;
      }
      FUN_080013c8(0,0x27);
      FUN_08010cb0(0x13);
      return;
    default:
      return;
    }
    goto LAB_08011082;
  }
  switch(param_1) {
  case 4:
    if (DAT_2000d20d != '(') {
      if (DAT_2000d20d == '\'') {
        FUN_08010bd0();
        FUN_08010cb0(0x27);
        FUN_08013714(0);
      }
      if (-1 < (char)DAT_2000d20c) {
        iVar2 = FUN_080134fc();
        if (iVar2 == 0) {
          FUN_08012250();
          return;
        }
        FUN_08013c34(0);
        return;
      }
      iVar2 = FUN_08013daa();
      if (iVar2 != 0) {
        return;
      }
      FUN_08010d48();
      FUN_08010e00(0,1);
      bVar4 = (~DAT_2000d21f & 0x10) == 0;
      if (bVar4) {
        DAT_2000d21f = DAT_2000d21f ^ 0x10;
        FUN_08010cb0(0x26);
      }
      else {
        DAT_2000d21f = DAT_2000d21f ^ 0x10;
        FUN_08010c60();
      }
      bVar4 = !bVar4;
      uVar1 = 0x24;
LAB_08011076:
      FUN_080013c8(3,uVar1,bVar4);
      uVar3 = 0x27;
      uVar1 = 3;
LAB_08011082:
      FUN_080013c8(uVar1,uVar3,bVar4);
      return;
    }
    FUN_080013c8(0,0x24,1);
    FUN_080135f4(1);
    goto LAB_08011002;
  case 5:
    if (DAT_2000d20d != '(') {
      if (-1 < (char)DAT_2000d20c) {
        FUN_0801346c();
        return;
      }
      FUN_08010d48();
      FUN_08010e00(0,1);
      iVar2 = FUN_08013daa();
      if (iVar2 != 0) {
        return;
      }
      if ((~DAT_2000d21f & 0x20) == 0) {
        DAT_2000d21f = DAT_2000d21f ^ 0x20;
        FUN_08010cb0(0x28);
        bVar4 = false;
      }
      else {
        DAT_2000d21f = DAT_2000d21f ^ 0x20;
        iVar2 = FUN_080134fc();
        if (iVar2 != 0) {
          FUN_08013c34(0);
        }
        iVar2 = FUN_080134f0();
        if (iVar2 != 0) {
          FUN_0801346c();
        }
        FUN_08010c60(0x28);
        FUN_08013594();
        bVar4 = true;
      }
      uVar1 = 0x25;
      goto LAB_08011076;
    }
    FUN_080013c8(0,0x25,1);
    FUN_08013714(1);
LAB_08011002:
    if ((char)DAT_2000d20c < '\0') {
      DAT_2000d21e = '\x01';
    }
    break;
  case 6:
    if ((DAT_2000d20d != '(') && ((-1 < (char)DAT_2000d20c || (iVar2 = FUN_08013daa(), iVar2 == 0)))
       ) {
      if (DAT_2000d20d == '\'') {
        FUN_08010bd0();
        FUN_08010cb0(0x27);
        FUN_08013714(0);
      }
      uVar1 = 1;
      goto LAB_08010fd4;
    }
    break;
  case 7:
    DAT_2000d20c = DAT_2000d20c | 0x80;
    FUN_080013c8(0,0x27,1);
    if (DAT_2000d20d != '(') {
      FUN_08010d48();
      if ((DAT_2000d20d == '$') && ((DAT_2000d20c & 0x40) == 0)) {
        FUN_08010e00(DAT_2000d20c & 0x40,1);
      }
      if ((DAT_2000d20d != '$') && (DAT_2000d20d != '\'')) {
        FUN_08010e00(0,1);
        FUN_08010c60(0x13);
        return;
      }
    }
  }
  return;
}



// ---- FUN_080111bc @ 080111bc

void FUN_080111bc(uint param_1)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  
  iVar1 = FUN_08013daa();
  if ((iVar1 == 0) || (param_1 = param_1 & 0x30, param_1 != 0)) {
    uVar8 = 1;
    uVar7 = 0;
    do {
      if ((param_1 & uVar8) == 0) goto LAB_0801120e;
      uVar6 = (int)(uint)DAT_2000d21c >> (uVar7 & 0xff);
      uVar2 = uVar6 & 1;
      uVar6 = ~uVar6 & 1;
      switch(uVar7) {
      case 1:
        uVar5 = 2;
        uVar4 = 0x2a;
        uVar3 = 1;
        goto LAB_0801120a;
      case 2:
        uVar5 = 4;
        uVar4 = 0x2b;
        uVar3 = 2;
        goto LAB_0801120a;
      case 3:
        FUN_08012f2c();
        break;
      case 4:
        uVar3 = 0xffffffff;
        goto LAB_0801123c;
      case 5:
        uVar3 = 1;
LAB_0801123c:
        FUN_08013570(uVar3);
        goto LAB_0801120e;
      case 6:
        FUN_080132d0();
        break;
      case 7:
        FUN_08013330();
        break;
      case 8:
        FUN_08013390();
        break;
      case 9:
        FUN_08012d98(uVar6);
        goto LAB_08011260;
      case 10:
        if (uVar2 == 0) {
          DAT_2000d21c = DAT_2000d21c & 0xf7ff;
          FUN_08012de8();
        }
        FUN_08012db4(uVar6);
        goto LAB_08011260;
      case 0xb:
        if (uVar2 == 0) {
          DAT_2000d21c = DAT_2000d21c & 0xfbff;
          FUN_08012db4();
        }
        FUN_08012de8(uVar6);
        goto LAB_08011260;
      case 0xc:
        FUN_08012e50(uVar6);
LAB_08011260:
        DAT_2000d21c = (ushort)(1 << (uVar7 & 0xff)) ^ DAT_2000d21c;
        FUN_08010d20();
        goto LAB_0801120e;
      case 0xd:
        FUN_08012ed8();
        break;
      case 0xe:
        FUN_08012e90();
        break;
      case 0xf:
        FUN_08012f68();
        break;
      default:
        uVar5 = 1;
        uVar4 = 0x29;
        uVar3 = 0;
LAB_0801120a:
        FUN_08010ef4(uVar3,uVar4,uVar5);
        goto LAB_0801120e;
      }
      FUN_08001424(uVar7 & 0xff,4);
LAB_0801120e:
      uVar7 = uVar7 + 1;
      uVar8 = (uVar8 & 0x7fff) << 1;
    } while (uVar7 != 0x10);
  }
  return;
}



// ---- FUN_080112b8 @ 080112b8

void FUN_080112b8(uint param_1)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  bool bVar9;
  
  if (DAT_2000d222 == param_1) {
    return;
  }
  if (DAT_2000d20d == '+') {
    uVar1 = FUN_08013410();
    param_1 = param_1 & ((1 << (uVar1 & 0xff)) + -1) * 8;
  }
  uVar1 = param_1;
  if (DAT_2000d20d == '\0') {
LAB_080112f8:
    FUN_08012b60(uVar1);
    FUN_08010d20();
    bVar9 = true;
  }
  else {
    if (DAT_2000d20d == '(') {
      if ((char)DAT_2000d20c < '\0') goto LAB_0801135e;
LAB_080112f0:
      if (-1 < (char)DAT_2000d20c) goto LAB_080112f8;
    }
    else if (DAT_2000d20d != '+') {
LAB_0801135e:
      uVar1 = DAT_2000d224 & param_1;
      if (DAT_2000d20d == '(') goto LAB_080112f0;
    }
    bVar9 = false;
  }
  if (uVar1 != 0) {
    uVar6 = uVar1 & ~(uint)DAT_2000d224 & 0xffff;
    bVar9 = false;
    uVar7 = 0;
    uVar8 = 0xffffff;
    uVar2 = 0x18;
    uVar3 = DAT_2000d228;
    do {
      uVar5 = uVar3 >> uVar2 & 0xff;
      if (uVar5 == 0xff) {
LAB_080113c2:
        if (uVar2 == 0) {
          if (bVar9) {
            DAT_2000d228 = uVar3;
          }
          goto LAB_080113ca;
        }
      }
      else {
        if (-1 < ((int)uVar1 >> uVar5) << 0x1f) {
          uVar3 = uVar8 & uVar3 | 0xff000000 | (uVar7 & uVar3) >> 8;
          bVar9 = true;
          goto LAB_080113c2;
        }
        if (uVar2 == 0) goto LAB_080114e0;
      }
      uVar2 = uVar2 - 8 & 0xff;
      uVar8 = uVar8 >> 8;
      uVar7 = uVar7 >> 8 | 0xff000000;
    } while( true );
  }
  if (DAT_2000d224 != 0) {
    if (!bVar9) {
      FUN_08012b60();
      FUN_08010d20();
    }
    FUN_0801368c();
    DAT_2000d228 = 0xffffffff;
  }
  DAT_2000d224 = 0;
  goto LAB_08011324;
LAB_080114e0:
  if (bVar9) {
    DAT_2000d228 = uVar3;
  }
  if (uVar6 != 0) {
LAB_080113ca:
    uVar3 = DAT_2000d228 & 0xff;
    if (uVar3 == 0xff) {
      if (uVar6 != 0) goto LAB_080113de;
LAB_08011404:
      FUN_0801368c();
    }
    else {
      if (uVar6 != 0) {
LAB_080113de:
        uVar3 = 0xffff;
        uVar2 = 0;
        do {
          if (((int)uVar6 >> (uVar2 & 0xff)) << 0x1f < 0) {
            uVar3 = uVar2 & 0xffff;
          }
          uVar2 = uVar2 + 1;
        } while (uVar2 != 0x10);
        if (uVar3 == 0xffff) goto LAB_08011404;
        DAT_2000d228 = uVar3 | DAT_2000d228 << 8;
      }
      FUN_08012cc8(uVar3);
    }
  }
  DAT_2000d224 = (ushort)uVar1;
LAB_08011324:
  if (DAT_2000d22c != param_1) {
    FUN_08015ba8();
    uVar1 = param_1 & ~(uint)DAT_2000d222;
    switch(DAT_2000d20d) {
    case '\x13':
      FUN_080111bc(uVar1);
      break;
    case '\x14':
      if (uVar1 == 0) {
        FUN_08013cac();
      }
      else {
        uVar3 = 0xf;
        do {
          if (((int)uVar1 >> (uVar3 & 0xff)) << 0x1f < 0) {
            FUN_08013cb8();
            break;
          }
          bVar9 = uVar3 != 0;
          uVar3 = uVar3 - 1;
        } while (bVar9);
      }
      break;
    case '$':
      if (DAT_2000d222 == 0) {
        uVar1 = 0xf;
        do {
          if (((int)param_1 >> (uVar1 & 0xff)) << 0x1f < 0) {
            FUN_08013d68(uVar1);
            FUN_08001424(uVar1 & 0xff,4);
            DAT_2000d220 = 1;
            if ((DAT_2000d20c & 0x40) == 0) {
              FUN_08010e00();
            }
            break;
          }
          bVar9 = uVar1 != 0;
          uVar1 = uVar1 - 1;
        } while (bVar9);
      }
      break;
    case '&':
      FUN_080130c8(uVar1);
      break;
    case '(':
      if (((char)DAT_2000d20c < '\0') && ((uVar1 & 0x30) != 0)) {
        FUN_080111bc();
        DAT_2000d21e = 1;
      }
      break;
    case ')':
      uVar3 = 0xf;
      do {
        if (((int)uVar1 >> (uVar3 & 0xff)) << 0x1f < 0) {
          FUN_080130fc(uVar3 - 2);
          break;
        }
        uVar3 = uVar3 - 1;
      } while (uVar3 != 1);
      break;
    case '*':
      uVar3 = 0xe;
      do {
        if (((int)uVar1 >> (uVar3 & 0xff)) << 0x1f < 0) {
          FUN_080131e8(uVar3 - 3);
          break;
        }
        uVar3 = uVar3 - 1;
      } while (uVar3 != 2);
      break;
    case '+':
      iVar4 = FUN_08013410();
      for (uVar3 = iVar4 + 2; 2 < (int)uVar3; uVar3 = uVar3 - 1) {
        if (((int)uVar1 >> (uVar3 & 0xff)) << 0x1f < 0) {
          FUN_0801313c(uVar3 - 3);
          break;
        }
      }
    }
    DAT_2000d222 = (ushort)param_1;
    DAT_2000d22c = DAT_2000d222;
  }
  return;
}



// ---- FUN_08011544 @ 08011544

void FUN_08011544(ushort param_1)

{
  DAT_2000d21c = DAT_2000d21c & 0x30 | param_1 & 0xffcf;
  if ((DAT_2000d20d == '\x13') || (DAT_2000d20d == '\0')) {
    FUN_08001414(0,1);
    return;
  }
  return;
}



// ---- FUN_08011570 @ 08011570

byte FUN_08011570(void)

{
  return DAT_2000d20c >> 7;
}



// ---- FUN_0801157c @ 0801157c

bool FUN_0801157c(void)

{
  return DAT_2000d20d == '+';
}



// ---- FUN_080115a8 @ 080115a8

void FUN_080115a8(void)

{
  uint uVar1;
  undefined4 in_r3;
  int iVar2;
  uint uVar3;
  uint uVar4;
  
  uVar3 = 1;
  do {
    uVar1 = (uint)DAT_2000d230;
    uVar4 = uVar3 + 1;
    if ((uVar1 == uVar4 * ((int)uVar1 / (int)uVar4)) &&
       (iVar2 = ((int)(uint)DAT_2000d231 >> (uVar3 & 0xff)) << 0x1f, -1 < iVar2)) {
      FUN_080104a4(uVar3,1,uVar1,iVar2,in_r3);
      DAT_2000d231 = (byte)(1 << (uVar3 & 0xff)) | DAT_2000d231;
    }
    uVar3 = uVar4;
  } while (uVar4 != 4);
  return;
}



// ---- FUN_080115e4 @ 080115e4

void FUN_080115e4(void)

{
  DAT_2000d230 = DAT_2000d230 + '\x01';
  if (DAT_2000d230 == '\f') {
    DAT_2000d230 = '\0';
  }
  DAT_2000d231 = 0;
  return;
}



// ---- FUN_08011634 @ 08011634

void FUN_08011634(void)

{
  DAT_2000d230 = 0;
  DAT_2000d231 = 0;
  return;
}



// ---- FUN_08011644 @ 08011644

void FUN_08011644(int param_1,int param_2)

{
  int iVar1;
  bool bVar2;
  
  bVar2 = DAT_2000d233 == '\x02';
  DAT_2000d233 = (char)param_1;
  if (bVar2) {
    if (param_1 != 2) {
      DAT_2000d234 = DAT_2000d230;
    }
  }
  else {
    if (param_2 != 0) goto LAB_0801165c;
    if (param_1 != 2) {
      return;
    }
    DAT_2000d230 = DAT_2000d234;
  }
  if (param_2 == 0) {
    return;
  }
LAB_0801165c:
  iVar1 = FUN_08011634();
  if (iVar1 == 2) {
    DAT_2000d230 = 0xb;
  }
  return;
}



// ---- FUN_08011684 @ 08011684

void FUN_08011684(void)

{
  dword dVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  
  if (DAT_2000d232 == '\x01') {
    iVar3 = 0;
    do {
      iVar4 = iVar3 + 1;
      FUN_080104a4(iVar3,0);
      iVar3 = iVar4;
    } while (iVar4 != 4);
    DAT_2000d232 = '\x02';
    dVar1 = TIM10_CNT;
    uVar2 = DAT_2000df00;
    if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
      uVar2 = DAT_2000df00 + 1;
    }
    DAT_2000d238 = dVar1 | (uVar2 >> 1) << 0x10;
  }
  else if (DAT_2000d232 == '\x03') {
    DAT_2000d232 = '\x02';
  }
  return;
}



// ---- FUN_080116d8 @ 080116d8

void FUN_080116d8(void)

{
  FUN_08011684();
  if (DAT_2000d232 - 2 < 2) {
    DAT_2000d232 = 3;
    return;
  }
  FUN_080104a4(0,1);
  DAT_2000d232 = 1;
  if (DAT_2000d233 == '\x01') {
    FUN_080115a8();
    FUN_080115e4();
    return;
  }
  if (DAT_2000d233 == '\x02') {
    FUN_080115a8();
    return;
  }
  return;
}



// ---- FUN_080116f8 @ 080116f8

void FUN_080116f8(void)

{
  dword dVar1;
  uint uVar2;
  
  if (DAT_2000d232 - 2 < 2) {
    dVar1 = TIM10_CNT;
    uVar2 = DAT_2000df00;
    if (((DAT_2000df00 & 1) != 0) && (dVar1 < 0x4000)) {
      uVar2 = DAT_2000df00 + 1;
    }
    if (0x5207f < (dVar1 | (uVar2 >> 1) << 0x10) - DAT_2000d238) {
      if (DAT_2000d232 == 2) {
        DAT_2000d232 = 0;
        return;
      }
      FUN_080104a4(0,1);
      DAT_2000d232 = 1;
      if (DAT_2000d233 == '\x01') {
        FUN_080115a8();
        FUN_080115e4();
        return;
      }
      if (DAT_2000d233 == '\x02') {
        FUN_080115a8();
        return;
      }
      return;
    }
  }
  return;
}



// ---- FUN_08011748 @ 08011748

void FUN_08011748(void)

{
  DAT_424102ac = DAT_2000d23c ^ 1;
  DAT_2000d23e = 0x1e;
  if (DAT_2000d240 == '\0') {
    DAT_2000d241 = 4;
  }
  return;
}



// ---- FUN_0801176c @ 0801176c

void FUN_0801176c(void)

{
  undefined4 in_r3;
  
  FUN_08010658(0,2,0,in_r3,in_r3);
  DAT_2000d244 = 1;
  DAT_2000d242 = 0;
  DAT_2000d243 = 0;
  DAT_2000d24c = 0;
  DAT_2000d24e = 0;
  DAT_2000d250 = 0;
  DAT_2000d254 = 0;
  DAT_2000d258 = 0;
  DAT_2000d25c = 0;
  DAT_2000d260 = 0;
  if (DAT_2000d248 < 0x400) {
    DAT_2000d248 = 0x400;
  }
  DAT_2000d261 = ((char)(DAT_2000d262 - 1) -
                 DAT_2000d263 * (char)((int)(DAT_2000d262 - 1) / (int)(uint)DAT_2000d263)) + '\x01';
  return;
}



// ---- FUN_080117c0 @ 080117c0

void FUN_080117c0(void)

{
  undefined4 in_r3;
  
  FUN_0801068c(2,0xff,0,in_r3,in_r3);
  DAT_2000d264 = DAT_2000d268;
  DAT_2000d26c = 1;
  return;
}



// ---- FUN_080117e0 @ 080117e0

char FUN_080117e0(void)

{
  char cVar1;
  byte bVar2;
  
  cVar1 = DAT_2000d262;
  FUN_080117c0();
  DAT_2000d26d = 0;
  bVar2 = 0x48 - DAT_2000d262;
  DAT_2000d26e = DAT_2000d26f;
  while( true ) {
    FUN_080169fc(0xf8);
    DAT_2000d26e = DAT_2000d26e + -1;
    if (bVar2 < DAT_2000d263) break;
    bVar2 = bVar2 - DAT_2000d263;
  }
  DAT_2000d261 = DAT_2000d263 - bVar2;
  return 'I' - cVar1;
}



// ---- FUN_08011864 @ 08011864

void FUN_08011864(uint *param_1,uint param_2)

{
  char cVar1;
  
  if (param_2 < 0x100) {
    *param_1 = 0x1000400;
    return;
  }
  cVar1 = '\x01';
  for (; param_2 < 0x400; param_2 = param_2 << 1) {
    cVar1 = cVar1 << 1;
  }
  *param_1 = param_2;
  *(char *)((int)param_1 + 3) = cVar1;
  return;
}



// ---- FUN_08011888 @ 08011888

void FUN_08011888(void)

{
  byte bVar1;
  undefined4 uVar2;
  
  if (((DAT_2000d242 < 2) && (DAT_2000d243 != 2)) || (DAT_2000d27c != 0)) {
    DAT_2000d262 = DAT_2000d262 + -1;
    if (DAT_2000d262 == '\0') {
      if (DAT_2000d244 != '\0') {
        if ((DAT_2000d27e != 0) || (bVar1 = 0, DAT_2000d27f == '\0')) {
          bVar1 = FUN_08011748();
        }
        DAT_2000d27e = bVar1 ^ 1;
      }
      DAT_2000d26d = DAT_2000d26d + 1 & 3;
      if (DAT_2000d26d == 0) {
        FUN_080117c0();
      }
      DAT_2000d280 = DAT_2000d26d & 1;
      if ((DAT_2000d26d & 1) == 0) {
        DAT_2000d284 = DAT_2000d28c;
        DAT_2000d288 = DAT_2000d290;
      }
      else {
        DAT_2000d280 = 1;
      }
      DAT_2000d262 = 'H';
      uVar2 = 1;
      if (DAT_2000d242 < 2) {
        DAT_2000d244 = '\x01';
      }
    }
    else {
      uVar2 = 0;
    }
    FUN_080137e8(uVar2);
  }
  if (((DAT_2000d242 < 2) || (DAT_2000d26e != '\0')) &&
     (DAT_2000d261 = DAT_2000d261 + -1, DAT_2000d261 == '\0')) {
    if (DAT_2000d243 < 2) {
      FUN_080169fc(0xf8);
    }
    DAT_2000d261 = DAT_2000d263;
    DAT_2000d26e = DAT_2000d26e + -1;
  }
  return;
}



// ---- FUN_08011958 @ 08011958

void FUN_08011958(uint *param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int extraout_r2;
  uint uVar2;
  
  uVar2 = (*param_1 & 0xffffff) >> (*(byte *)((int)param_1 + 3) - 1 & 0xff);
  iVar1 = (int)(uVar2 * (int)DAT_2000d294) / 100;
  if (iVar1 < 0) {
    if (0x2bf < uVar2 + iVar1) goto LAB_0801198c;
    if (0x2bf < uVar2) {
      iVar1 = 0x2c0 - uVar2;
      goto LAB_0801198c;
    }
  }
  else {
    if (0x2bf < uVar2 - iVar1) goto LAB_0801198c;
    if (0x2bf < uVar2) {
      iVar1 = uVar2 - 0x2c0;
      goto LAB_0801198c;
    }
  }
  iVar1 = 0;
LAB_0801198c:
  FUN_08011864(&DAT_2000d28c,iVar1 + uVar2,&DAT_2000d23c,uVar2,param_4);
  FUN_08011864(&DAT_2000d290,uVar2 - iVar1);
  if (((*(uint *)(extraout_r2 + 0x48) & 0xffffff) == 0) || (param_2 != 0)) {
    *(undefined4 *)(extraout_r2 + 0x48) = *(undefined4 *)(extraout_r2 + 0x50);
    *(undefined4 *)(extraout_r2 + 0x4c) = *(undefined4 *)(extraout_r2 + 0x54);
  }
  return;
}



// ---- FUN_080119d8 @ 080119d8

void FUN_080119d8(void)

{
  uint uVar1;
  uint uVar2;
  undefined4 extraout_r2;
  int iVar3;
  int iVar4;
  
  uVar1 = (DAT_2000d298 & 0xffffff) >> ((DAT_2000d298 >> 0x18) - 1 & 0xff);
  uVar2 = (DAT_2000d29c & 0xffffff) >> ((DAT_2000d29c >> 0x18) - 1 & 0xff);
  iVar3 = (int)DAT_2000d294;
  if (iVar3 < 1) {
    iVar4 = 0;
    if (iVar3 != 0) {
      iVar4 = (int)(uVar1 * -iVar3) / 100;
      if (uVar1 - iVar4 < 0x2c0) {
        if (uVar1 < 0x2c0) {
          iVar4 = 0;
        }
        else {
          iVar4 = uVar1 - 0x2c0;
        }
      }
      iVar4 = -iVar4;
    }
  }
  else {
    iVar4 = (int)(uVar2 * iVar3) / 100;
    if (uVar2 - iVar4 < 0x2c0) {
      if (uVar2 < 0x2c0) {
        iVar4 = 0;
      }
      else {
        iVar4 = uVar2 - 0x2c0;
      }
    }
  }
  FUN_08011864(&DAT_2000d28c,uVar1 + iVar4,uVar2 - iVar4);
  FUN_08011864(&DAT_2000d290,extraout_r2);
  DAT_2000d284 = DAT_2000d28c;
  DAT_2000d288 = DAT_2000d290;
  return;
}



// ---- FUN_08011a6c @ 08011a6c

void FUN_08011a6c(void)

{
  bool bVar1;
  char cVar2;
  char cVar3;
  short sVar4;
  
  sVar4 = DAT_2000d27c;
  cVar2 = DAT_2000d26f;
  cVar3 = DAT_2000d26e;
  bVar1 = DAT_2000d2a0 == '\0';
  if (bVar1) {
    DAT_2000d27c = DAT_2000d27c + -0x48;
    cVar2 = -DAT_2000d26f;
  }
  else {
    FUN_080119d8();
    DAT_2000d27c = sVar4 + 0x48;
  }
  DAT_2000d26e = cVar3 + cVar2;
  DAT_2000d2a0 = bVar1;
  return;
}



// ---- FUN_08011ab4 @ 08011ab4

void FUN_08011ab4(void)

{
  DAT_2000d24c = DAT_2000d24c + 1;
  DAT_2000d274 = DAT_2000d274 + 1;
  return;
}



// ---- FUN_08011ac8 @ 08011ac8

void FUN_08011ac8(void)

{
  DAT_2000d268 = 0x50;
  DAT_2000d2be = 0xa0;
  return;
}



// ---- FUN_08011b10 @ 08011b10

void FUN_08011b10(uint param_1)

{
  undefined1 uVar1;
  uint uVar2;
  int iVar3;
  
  DAT_2000d2c2 = (undefined2)param_1;
  if ((DAT_2000d242 == '\x03') || (DAT_2000d243 == '\x02')) {
    return;
  }
  if (0x3fe < param_1) {
    param_1 = 0x3ff;
  }
  if (DAT_2000d2c4 == '\0') {
    param_1 = param_1 >> 2;
    if (param_1 < 0xa0) {
      uVar2 = param_1 * 10 + 0x460;
    }
    else if (param_1 < 0xf6) {
      uVar2 = (param_1 - 0xa0) * 0x14 + 0xaa0;
    }
    else {
      uVar2 = (param_1 - 0xf6) * 0x28 + 0x1158;
    }
  }
  else {
    uVar2 = (0x40 - (param_1 & 0x3f)) * (uint)*(ushort *)(&UNK_0801a83c + (param_1 >> 6) * 2) +
            (uint)*(ushort *)(&UNK_0801a83e + (param_1 >> 6) * 2) * (param_1 & 0x3f) >> 6;
    if (11999 < uVar2) {
      uVar2 = 12000;
    }
  }
  iVar3 = ((uVar2 >> DAT_2000d279) / 10) * 10;
  uVar2 = iVar3 + (iVar3 * (uint)DAT_2000d2c6 >> 10);
  if (uVar2 < 0x2ee1) {
    DAT_2000e0c0 = uVar2;
    if (uVar2 < 6000) {
      uVar1 = 1;
      goto LAB_08011b6e;
    }
  }
  else {
    DAT_2000e0c0 = 12000;
  }
  uVar2 = DAT_2000e0c0 >> 1;
  uVar1 = 2;
LAB_08011b6e:
  DAT_2000d2c8 = CONCAT13(uVar1,(int3)(0x823555 / (ulonglong)uVar2));
  FUN_08011958(&DAT_2000d2c8,0);
  FUN_08011ac8();
  return;
}



// ---- FUN_08011c0c @ 08011c0c

void FUN_08011c0c(void)

{
  byte bVar1;
  int iVar2;
  uint uVar3;
  
  if (DAT_2000d242 == '\0') {
    DAT_2000d2cc = 2000;
    if (DAT_2000d243 == 2) {
      FUN_080169fc(0xf8);
    }
    iVar2 = DAT_2000d2d0;
    bVar1 = DAT_2000d243;
    DAT_2000d2d0 = DAT_2000d274;
    if (DAT_2000d243 == 0) {
      DAT_2000d243 = 1;
      DAT_2000d2d4 = bVar1;
      DAT_2000d2d5 = bVar1;
      DAT_2000d2d8 = 0;
      DAT_2000d2dc = 0;
    }
    else {
      if (DAT_2000d2e0 == '\0') {
        uVar3 = DAT_2000d274 - iVar2;
        if (0xfffe < uVar3) {
          uVar3 = 0xffff;
        }
      }
      else {
        uVar3 = (uint)DAT_2000d2e2;
        DAT_2000d2e0 = '\0';
      }
      DAT_2000d2e2 = (ushort)uVar3;
      *(ushort *)(&DAT_2000d2e4 + (uint)DAT_2000d2d5 * 2) = DAT_2000d2e2;
      uVar3 = DAT_2000d2d5 + 1;
      DAT_2000d2d5 = (byte)uVar3;
      if ((uVar3 & 0xff) == 0x30) {
        DAT_2000d2d5 = 0;
      }
    }
  }
  return;
}



// ---- FUN_08011c8c @ 08011c8c

void FUN_08011c8c(void)

{
  char cVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  
  cVar1 = DAT_2000d243;
  if (DAT_2000d243 == '\0') {
    return;
  }
  uVar2 = (uint)DAT_2000d2d4;
  if (DAT_2000d2d5 == uVar2) {
    return;
  }
  DAT_2000d2d4 = (byte)(uVar2 + 1);
  if ((uVar2 + 1 & 0xff) == 0x30) {
    DAT_2000d2d4 = 0;
  }
  if (DAT_2000d2dc + 1 != (uint)DAT_2000d26f * 2) {
    DAT_2000d2d8 = (uint)*(ushort *)(&DAT_2000d2e4 + uVar2 * 2) + DAT_2000d2d8;
    DAT_2000d2dc = DAT_2000d2dc + 1;
    return;
  }
  uVar3 = DAT_2000d260 + 1;
  (&DAT_2000d250)[DAT_2000d260] = (uint)*(ushort *)(&DAT_2000d2e4 + uVar2 * 2) + DAT_2000d2d8;
  if ((uVar3 & 0xff) == 4) {
    DAT_2000d260 = 0;
  }
  else {
    DAT_2000d260 = (byte)uVar3;
  }
  DAT_2000d2d8 = 0;
  DAT_2000d2dc = 0;
  if ((DAT_2000d250 - 1U < 10000) && (DAT_2000d254 - 1U < 10000)) {
    iVar4 = DAT_2000d250 + DAT_2000d254;
    uVar2 = (uint)(iVar4 * 7) >> 3;
    uVar3 = (uint)(iVar4 * 9) >> 3;
    if (((uint)(DAT_2000d250 * 2) < uVar2) ||
       (((uVar3 < (uint)(DAT_2000d250 * 2) || ((uint)(DAT_2000d254 * 2) < uVar2)) ||
        (uVar3 < (uint)(DAT_2000d254 * 2))))) goto LAB_08011da4;
    uVar2 = (uint)(iVar4 * 0x400) / 0x120;
    if (cVar1 != '\x02') goto LAB_08011d5c;
LAB_08011d40:
    if (0x47 < DAT_2000d27c) {
      DAT_2000d262 = 1;
      FUN_08011888();
    }
    if (uVar2 != 0) goto LAB_08011d5c;
  }
  else {
LAB_08011da4:
    if (cVar1 == '\x02') {
      uVar2 = 0;
      goto LAB_08011d40;
    }
  }
  if (DAT_2000d243 != '\x02') {
    return;
  }
  uVar2 = 0;
LAB_08011d5c:
  if (DAT_2000d243 == '\x01') {
    DAT_2000d243 = '\x02';
    FUN_08010658(0);
  }
  if (uVar2 != 0) {
    FUN_08011864(&DAT_2000d2c8,uVar2);
    FUN_08011ac8();
    FUN_08011958(&DAT_2000d2c8,1);
  }
  DAT_2000d280 = 0;
  DAT_2000d27c = 0x90;
  DAT_2000d262 = 1;
  DAT_2000d261 = 1;
  DAT_2000d24e = 0;
  DAT_2000d24c = 0;
  DAT_2000d248 = 0x400;
  return;
}



// ---- FUN_08011dd4 @ 08011dd4

void FUN_08011dd4(int param_1)

{
  if (param_1 == 0) {
    if (DAT_2000d242 != '\0') {
      FUN_0801176c();
    }
    DAT_2000d242 = 0;
    FUN_08011b10(DAT_2000d2c2);
    return;
  }
  if (DAT_2000d242 == '\0') {
    if (DAT_2000d243 != '\0') {
      FUN_0801176c();
      FUN_08011b10(DAT_2000d2c2);
    }
    DAT_2000d2b8 = 1000;
    DAT_2000d242 = '\x01';
  }
  return;
}



// ---- FUN_08011e18 @ 08011e18

void FUN_08011e18(void)

{
  int *piVar1;
  byte bVar2;
  char cVar3;
  uint uVar4;
  uint uVar5;
  int extraout_r2;
  ushort uVar6;
  short sVar7;
  int iVar8;
  bool bVar9;
  int local_38 [4];
  uint local_28 [5];
  
  uVar4 = FUN_08000c64(1);
  if ((int)(uVar4 << 0x1e) < 0) {
    FUN_08011dd4(uVar4 & 1);
  }
  if ((DAT_2000d242 == 1) && (DAT_2000d2b8 == 0)) {
    DAT_2000d242 = 2;
    DAT_2000d244 = 0;
    if (DAT_2000d262 < 2) {
      DAT_2000d27c = DAT_2000d2b8;
      DAT_2000d248 = 0;
      DAT_2000d26e = DAT_2000d244;
    }
    else {
      DAT_2000d27c = DAT_2000d262 - 1;
      DAT_2000d26e = (byte)(DAT_2000d27c / DAT_2000d263);
    }
    FUN_08010658(0,2,1);
  }
  iVar8 = DAT_2000d348;
  if (DAT_2000d278 == '\0') goto LAB_08011e86;
  DAT_2000d278 = '\0';
  if (DAT_2000d279 != 0) {
    if (DAT_2000d27a != '\0') {
      DAT_2000d27a = DAT_2000d27a + -1;
      goto LAB_08011e86;
    }
    DAT_2000d27a = (char)(1 << (uint)DAT_2000d279) + -1;
  }
  DAT_2000d348 = DAT_2000d270;
  uVar4 = DAT_2000d260 + 1;
  (&DAT_2000d250)[DAT_2000d260] = DAT_2000d270 - iVar8;
  cVar3 = DAT_2000d27f;
  if ((uVar4 & 0xff) == 4) {
    DAT_2000d260 = 0;
  }
  else {
    DAT_2000d260 = (byte)uVar4;
  }
  uVar5 = DAT_2000d260 & 1;
  local_38[0] = 0;
  local_38[1] = 0;
  iVar8 = 0;
  uVar4 = uVar5;
  do {
    piVar1 = &DAT_2000d250 + iVar8;
    if (9999 < *piVar1 - 1U) goto LAB_08011f36;
    iVar8 = iVar8 + 1;
    local_38[uVar4] = local_38[uVar4] + *piVar1;
    uVar4 = uVar4 ^ 1;
  } while (iVar8 != 4);
  local_28[2] = (uint)(local_38[0] * 7) >> 3;
  local_28[0] = (uint)(local_38[0] * 9) >> 3;
  local_28[3] = (uint)(local_38[1] * 7) >> 3;
  local_28[1] = (uint)(local_38[1] * 9) >> 3;
  iVar8 = 0;
  do {
    if (((uint)((&DAT_2000d250)[iVar8] * 2) < local_28[uVar5 + 2]) ||
       (local_28[uVar5] < (uint)((&DAT_2000d250)[iVar8] * 2))) goto LAB_08011f36;
    iVar8 = iVar8 + 1;
    uVar5 = uVar5 ^ 1;
  } while (iVar8 != 4);
  local_38[2] = (uint)(local_38[0] << 10) / 0x90;
  if (DAT_2000d27f != '\0') {
    local_38[2] = (uint)local_38[2] >> 1;
  }
  FUN_08011864(&DAT_2000d298,local_38[2]);
  local_38[3] = (uint)(extraout_r2 << 10) / 0x90;
  if (cVar3 != '\0') {
    local_38[3] = (uint)local_38[3] >> 1;
  }
  FUN_08011864(&DAT_2000d29c,local_38[3]);
  DAT_2000d28c = DAT_2000d298;
  DAT_2000d290 = DAT_2000d29c;
  bVar9 = true;
LAB_08011f38:
  if (1 < DAT_2000d242) {
    if (bVar9) {
      DAT_2000d242 = 3;
      FUN_08011ac8();
    }
    if (DAT_2000d27f == '\0') {
      bVar2 = DAT_2000d2a0 ^ 1;
      if (DAT_2000d2a0 == 1) {
        if (DAT_2000d280 == 0) {
          DAT_2000d262 = DAT_2000d2a0;
          DAT_2000d2a0 = bVar2;
          FUN_08011888();
          bVar2 = DAT_2000d2a0;
        }
        DAT_2000d2a0 = bVar2;
        DAT_2000d280 = 1;
        if (DAT_2000d26e != 0) {
          for (uVar4 = 0; uVar4 < DAT_2000d26e; uVar4 = uVar4 + 1) {
            FUN_080169fc(0xf8);
          }
        }
        FUN_080119d8();
        bVar2 = DAT_2000d2a0;
      }
    }
    else {
      if (0x47 < DAT_2000d27c) {
        DAT_2000d262 = 1;
        FUN_08011888();
      }
      if (DAT_2000d26e != 0) {
        for (uVar4 = 0; uVar4 < DAT_2000d26e; uVar4 = uVar4 + 1) {
          FUN_080169fc(0xf8);
        }
      }
      DAT_2000d280 = 0;
      FUN_08011958(&DAT_2000d298,1);
      bVar2 = DAT_2000d2a0;
    }
    DAT_2000d2a0 = bVar2;
    if ((DAT_2000d27f != '\0') || (DAT_2000d2a0 == 0)) {
      DAT_2000d27c = 0x90;
      DAT_2000d26e = DAT_2000d26f << 1;
      DAT_2000d248 = 0x400;
      DAT_2000d262 = 1;
      DAT_2000d261 = 1;
      DAT_2000d24c = 0;
      DAT_2000d24e = 0;
      DAT_2000d27e = 1;
    }
  }
LAB_08011e86:
  if (DAT_2000d24c != DAT_2000d24e) {
    DAT_2000d24e = DAT_2000d24e + 1;
    if ((0x3ff < DAT_2000d248) && (DAT_2000d248 = DAT_2000d248 - 0x400, DAT_2000d248 < 0x400)) {
      uVar4 = 0;
      bVar2 = *(byte *)((int)&DAT_2000d284 + (uint)DAT_2000d280 * 4 + 3);
      while ((uVar4 < bVar2 &&
             ((FUN_08011888(), DAT_2000d27c == 0 ||
              (((DAT_2000d242 < 2 && (DAT_2000d243 != '\x02')) ||
               (uVar6 = DAT_2000d27c - 1, bVar9 = DAT_2000d27c != 1, DAT_2000d27c = uVar6, bVar9))))
             ))) {
        uVar4 = uVar4 + 1;
      }
      DAT_2000d248 = ((&DAT_2000d284)[DAT_2000d280] & 0xffffff) + DAT_2000d248;
    }
    if ((DAT_2000d2b6 != 0) &&
       (sVar7 = DAT_2000d2b6 + -1, bVar9 = DAT_2000d2b6 == 1, DAT_2000d2b6 = sVar7, bVar9)) {
      NVIC_ISER0 = 0x100;
    }
    if ((DAT_2000d2bc != 0) &&
       (sVar7 = DAT_2000d2bc + -1, bVar9 = DAT_2000d2bc == 1, DAT_2000d2bc = sVar7, bVar9)) {
      NVIC_ISER1 = 0x100;
    }
    if (DAT_2000d2b8 != 0) {
      DAT_2000d2b8 = DAT_2000d2b8 - 1;
    }
    if (((DAT_2000d23e != 0) &&
        (sVar7 = DAT_2000d23e + -1, bVar9 = DAT_2000d23e == 1, DAT_2000d23e = sVar7, bVar9)) &&
       (DAT_424102ac = DAT_2000d344 ^ 1, DAT_2000d240 != '\0')) {
      DAT_2000d241 = '\x04';
    }
    if (DAT_2000d241 != '\0') {
      DAT_2000d241 = DAT_2000d241 + -1;
    }
    if (DAT_2000d264 != 0) {
      DAT_2000d264 = DAT_2000d264 + -1;
    }
    if (DAT_2000d2c0 != '\0') {
      DAT_2000d2c0 = DAT_2000d2c0 + -1;
    }
    if (DAT_2000d243 != '\0') {
      if (DAT_2000d2cc != 0) {
        DAT_2000d2cc = DAT_2000d2cc + -1;
      }
      if (DAT_2000d2cc == 0) {
        FUN_0801176c();
        FUN_08011b10(DAT_2000d2c2);
      }
    }
    FUN_08013514();
  }
  FUN_08011c8c();
  if ((DAT_2000d26c != '\0') && (DAT_2000d264 == 0)) {
    FUN_0801068c(2,0,0x20);
    DAT_2000d26c = '\0';
  }
  if ((DAT_2000d2bf == '\0') || (DAT_2000d2c0 != '\0')) {
    return;
  }
  DAT_2000d2c0 = 0;
  DAT_2000d2bf = 0;
  return;
LAB_08011f36:
  bVar9 = false;
  goto LAB_08011f38;
}



// ---- FUN_080121f8 @ 080121f8

void FUN_080121f8(void)

{
  if (1 < DAT_2000d242) {
    return;
  }
  if (DAT_2000d27f == '\0') {
    if (0x23 < DAT_2000d262) goto LAB_0801220c;
  }
  else if (DAT_2000d27e == '\0') {
LAB_0801220c:
    DAT_2000d244 = 0;
    goto LAB_08012210;
  }
  DAT_2000d244 = 1;
LAB_08012210:
  if (DAT_2000d248 == 0) {
    DAT_2000d248 = 0x400;
  }
  DAT_2000d280 = 1;
  DAT_2000d27e = DAT_2000d244;
  DAT_2000d26d = 3;
  DAT_2000d262 = 1;
  DAT_2000d261 = 1;
  DAT_2000d24e = 0;
  DAT_2000d24c = 0;
  return;
}



// ---- FUN_08012250 @ 08012250

/* WARNING: Removing unreachable block (ram,0x08013bfe) */

void FUN_08012250(void)

{
  char cVar1;
  char cVar2;
  undefined1 uVar3;
  undefined1 uVar4;
  int iVar5;
  undefined4 extraout_r3;
  undefined4 uVar6;
  uint uVar7;
  undefined4 unaff_r4;
  undefined4 unaff_r5;
  undefined4 unaff_r6;
  undefined4 unaff_r7;
  undefined4 unaff_lr;
  
  iVar5 = FUN_080134fc();
  if ((iVar5 != 0) && (iVar5 = FUN_080134f0(), iVar5 == 0)) {
    FUN_08013c34(1);
  }
  FUN_080169fc(0xfa);
  cVar2 = DAT_2000d2a0;
  cVar1 = DAT_2000d27f;
  if (DAT_2000d242 < 2) {
    if (DAT_2000d243 < 2) {
      FUN_080121f8();
      uVar4 = 0;
      uVar3 = 0;
    }
    else {
      DAT_2000d26d = 3;
      DAT_2000d248 = 0;
      DAT_2000d262 = 1;
      DAT_2000d280 = '\x01';
      if (DAT_2000d27f == '\0') {
        if (0x23 < (uint)DAT_2000d27c % 0x48) {
          DAT_2000d244 = DAT_2000d27f;
        }
      }
      else {
        DAT_2000d244 = DAT_2000d27e;
      }
      DAT_2000d27c = 1;
      uVar7 = (uint)DAT_2000d2d5;
      DAT_2000d2d4 = DAT_2000d2d5;
      DAT_2000d2d8 = 0;
      DAT_2000d2dc = (uint)DAT_2000d26f * 2 + -1;
      for (iVar5 = 0; iVar5 < DAT_2000d2dc; iVar5 = iVar5 + 1) {
        if (uVar7 == 0) {
          uVar7 = 0x2f;
        }
        else {
          uVar7 = uVar7 - 1 & 0xff;
        }
        DAT_2000d2d8 = DAT_2000d2d8 + (uint)*(ushort *)(&DAT_2000d2e4 + uVar7 * 2);
      }
      uVar4 = 0;
      uVar3 = 0;
    }
  }
  else if (DAT_2000d27f == '\0') {
    if (DAT_2000d2a0 == '\0') {
      if (DAT_2000d27c < 0x6c) {
        DAT_2000d26d = 3;
        DAT_2000d261 = DAT_2000d2a0;
        DAT_2000d26e = DAT_2000d2a0;
        if (DAT_2000d27c != 0) {
          FUN_08011a6c();
        }
        uVar3 = 1;
        DAT_2000d280 = '\x01';
        uVar4 = 0;
      }
      else {
        uVar4 = FUN_080117e0();
        DAT_2000d280 = cVar2;
        uVar3 = 0;
      }
    }
    else if (DAT_2000d27c < 0x24) {
      uVar3 = 1;
      DAT_2000d26d = 3;
      DAT_2000d261 = DAT_2000d27f;
      DAT_2000d26e = DAT_2000d27f;
      DAT_2000d280 = '\x01';
      uVar4 = 0;
    }
    else {
      uVar4 = FUN_080117e0();
      FUN_08011a6c();
      DAT_2000d280 = cVar1;
      uVar3 = 0;
    }
  }
  else {
    uVar3 = 0;
    if (DAT_2000d27c < 0x48) {
      DAT_2000d261 = '\0';
      DAT_2000d26e = '\0';
      uVar4 = 0;
      DAT_2000d26d = 3;
      uVar3 = 1;
    }
    else {
      uVar4 = FUN_080117e0();
    }
  }
  uVar7 = (uint)DAT_2000d3af;
  if (uVar7 != 0) {
    return;
  }
  FUN_08010448();
  if ((DAT_2000d372 != 0) && (DAT_2000d374 != DAT_2000d401)) {
    FUN_08013768();
  }
  DAT_2000d400 = 0x48;
  DAT_2000d3b0 = 0x47;
  DAT_2000d363 = 0xf;
  DAT_2000d3b7 = 0xf;
  DAT_2000d3fd = 1;
  DAT_2000d3fe = 1;
  DAT_2000d366 = 0;
  FUN_08011644(2);
  DAT_2000d3ac = 0;
  DAT_2000d3af = 1;
  uVar6 = 0;
  if (DAT_2000d3ad != '\0') {
    FUN_080013c8(0,0x25,1,DAT_2000d3ad,uVar7,unaff_r4,unaff_r5,unaff_r6,unaff_r7,unaff_lr);
    FUN_080013c8(2,0x25,0);
    uVar6 = extraout_r3;
  }
  DAT_2000d3fc = uVar4;
  DAT_2000d3ff = uVar3;
  FUN_080013c8(0,0x24,1,uVar6,uVar7,unaff_r4,unaff_r5,unaff_r6,unaff_r7,unaff_lr);
  DAT_2000d600 = DAT_2000d600 | 1;
  return;
}



// ---- FUN_080123a8 @ 080123a8

void FUN_080123a8(void)

{
  int iVar1;
  undefined4 in_r3;
  
  iVar1 = FUN_080134fc();
  if (iVar1 == 0) {
    return;
  }
  DAT_2000d34c = DAT_2000d2dc;
  DAT_2000d350 = DAT_2000d280;
  DAT_2000d354 = (uint)DAT_2000d27c;
  DAT_2000d358 = DAT_2000d262;
  DAT_2000d359 = DAT_2000d26d;
  DAT_2000d35a = DAT_2000d27e;
  if (DAT_2000d244 == '\0') {
    DAT_2000d35a = DAT_2000d27e ^ 1;
  }
  FUN_08013c34(0,DAT_2000d244,DAT_2000d35a,in_r3);
  return;
}



// ---- FUN_08012400 @ 08012400

/* WARNING: Removing unreachable block (ram,0x08013b80) */
/* WARNING: Removing unreachable block (ram,0x08013b88) */
/* WARNING: Removing unreachable block (ram,0x08013b92) */
/* WARNING: Removing unreachable block (ram,0x08013b96) */

void FUN_08012400(void)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  undefined4 unaff_r4;
  undefined4 unaff_r5;
  bool bVar4;
  
  iVar2 = FUN_080134fc();
  if (iVar2 != 0) {
    return;
  }
  if (DAT_2000d243 < 2) {
    FUN_080121f8();
  }
  else {
    DAT_2000d280 = DAT_2000d350;
    uVar3 = (uint)DAT_2000d26f * 2;
    DAT_2000d27c = (undefined2)DAT_2000d354;
    bVar4 = uVar3 <= DAT_2000d34c;
    DAT_2000d262 = DAT_2000d358;
    if (bVar4) {
      uVar3 = uVar3 - 1;
    }
    DAT_2000d2dc = DAT_2000d34c;
    DAT_2000d26d = DAT_2000d359;
    if (bVar4) {
      DAT_2000d2dc = uVar3;
    }
    DAT_2000d27e = DAT_2000d35a;
    DAT_2000d2d8 = 0;
    uVar3 = (uint)DAT_2000d2d5;
    DAT_2000d2d4 = DAT_2000d2d5;
    for (iVar2 = 0; iVar2 < (int)DAT_2000d2dc; iVar2 = iVar2 + 1) {
      if (uVar3 == 0) {
        uVar3 = 0x2f;
      }
      else {
        uVar3 = uVar3 - 1 & 0xff;
      }
      DAT_2000d2d8 = DAT_2000d2d8 + (uint)*(ushort *)(&DAT_2000d2e4 + uVar3 * 2);
    }
    DAT_2000d248 = 0;
  }
  cVar1 = DAT_2000d3af;
  if (DAT_2000d3af != '\0') {
    return;
  }
  FUN_08011644(2,0,0,&DAT_2000d360,&DAT_2000d360,unaff_r4,unaff_r5);
  DAT_2000d3ac = 0;
  DAT_2000d3af = 1;
  if (DAT_2000d3ad != '\0') {
    FUN_080013c8(0,0x25);
    FUN_080013c8(2,0x25,0);
  }
  DAT_2000d3ff = 1;
  DAT_2000d3fc = cVar1;
  FUN_080013c8(0,0x24,1);
  DAT_2000d600 = DAT_2000d600 | 1;
  return;
}



// ---- FUN_080124a8 @ 080124a8

void FUN_080124a8(uint param_1)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  
  iVar2 = FUN_080134fc();
  if ((iVar2 != 0) || (DAT_2000d243 < 2)) {
    return;
  }
  uVar3 = (uint)DAT_2000d26f;
  if ((param_1 & 1) == 0) {
    uVar3 = uVar3 << 1;
  }
  DAT_2000d26d = ((byte)param_1 & 0xf) + 3 & 3;
  DAT_2000d2dc = uVar3 - 1;
  bVar1 = (param_1 & 1) != 0;
  if (bVar1) {
    DAT_2000d354 = 0x49;
  }
  else {
    DAT_2000d354 = 1;
  }
  DAT_2000d35a = !bVar1;
  DAT_2000d350 = !bVar1;
  DAT_2000d2d8 = 0;
  DAT_2000d359 = DAT_2000d26d;
  uVar3 = (uint)DAT_2000d2d5;
  DAT_2000d262 = 1;
  DAT_2000d358 = 1;
  DAT_2000d248 = 0;
  DAT_2000d2d4 = DAT_2000d2d5;
  for (iVar2 = 0; iVar2 < DAT_2000d2dc; iVar2 = iVar2 + 1) {
    if (uVar3 == 0) {
      uVar3 = 0x2f;
    }
    else {
      uVar3 = uVar3 - 1 & 0xff;
    }
    DAT_2000d2d8 = DAT_2000d2d8 + (uint)*(ushort *)(&DAT_2000d2e4 + uVar3 * 2);
  }
  DAT_2000d34c = DAT_2000d2dc;
  if (DAT_2000d3af == '\0') {
    param_1 = param_1 & 7;
    iVar2 = param_1 * 2;
    if (param_1 != 0) {
      iVar2 = iVar2 + -1;
    }
    DAT_2000d3fc = DAT_2000d3af;
    DAT_2000d3b0 = 0x47;
    if (param_1 != 0) {
      DAT_2000d363 = (undefined1)(iVar2 >> 1);
    }
    else {
      DAT_2000d363 = 0xf;
    }
    DAT_2000d3b7 = DAT_2000d363;
    DAT_2000d3fd = 1;
    DAT_2000d3fe = 1;
    DAT_2000d3ff = 0;
  }
  return;
}



// ---- FUN_08012550 @ 08012550

undefined1 FUN_08012550(void)

{
  return DAT_2000d2b5;
}



// ---- FUN_0801255c @ 0801255c

undefined1 FUN_0801255c(void)

{
  return DAT_2000d2bb;
}



// ---- FUN_0801258c @ 0801258c

void FUN_0801258c(void)

{
  short sVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  
  if ((DAT_2000d242 == '\0') && (DAT_2000d243 < 2)) {
    DAT_2000d243 = 2;
    DAT_2000d2e0 = 1;
    DAT_2000d2cc = 2000;
    if (DAT_2000d2e2 == 0) {
      DAT_2000d2e2 = (short)(((DAT_2000d2c8 & 0xffffff) >> ((DAT_2000d2c8 >> 0x18) - 1 & 0xff)) /
                            0x1800);
    }
    sVar1 = DAT_2000d2e2;
    uVar4 = (uint)DAT_2000d2d5;
    uVar2 = (uint)DAT_2000d26f;
    for (iVar3 = 0; iVar3 < (int)uVar2; iVar3 = iVar3 + 1) {
      if (uVar4 == 0) {
        uVar4 = 0x2f;
      }
      else {
        uVar4 = uVar4 - 1;
      }
      *(short *)(&DAT_2000d2e4 + uVar4 * 2) = sVar1;
    }
  }
  return;
}



// ---- FUN_080125fc @ 080125fc

void FUN_080125fc(void)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = 0;
  for (uVar2 = (uint)DAT_2000e0f4; uVar2 != 0; uVar2 = uVar2 >> 1) {
    iVar1 = iVar1 + (uVar2 & 1);
  }
  DAT_2000d360 = (char)iVar1;
  return;
}



// ---- FUN_0801261c @ 0801261c

void FUN_0801261c(void)

{
  ushort uVar1;
  char cVar2;
  char cVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  int iVar8;
  
  uVar7 = (uint)DAT_2000e0fc;
  uVar4 = (uint)DAT_2000d363;
  (&DAT_2000e0dc)[uVar4] = DAT_2000d361 & 0xf | DAT_2000d362 << 4 | 0x80;
  cVar3 = DAT_2000d366;
  cVar2 = DAT_2000d365;
  if ((DAT_2000d364 == '\0') && ((DAT_2000d365 != '\0' || (-1 < (int)(uVar7 << 0x14))))) {
    if (DAT_2000d366 == '\0') {
      uVar5 = 0;
    }
    else {
      uVar5 = (uint)(DAT_2000d365 == '\0');
    }
    iVar6 = (uVar5 + 0x18) * 2;
    iVar8 = 1;
    *(ushort *)(&DAT_2000e0c8 + iVar6) = (ushort)(1 << uVar4) | *(ushort *)(&DAT_2000e0c8 + iVar6);
    uVar5 = (uint)DAT_2000d367;
    if ((uVar5 < 0x10) && (uVar4 != uVar5)) {
      if ((cVar3 != '\0') && (iVar8 = 0, cVar2 != '\0')) {
        iVar8 = 1;
      }
      iVar6 = 1;
      if ((cVar3 != '\0') && (iVar6 = 0, cVar2 != '\0')) {
        iVar6 = 1;
      }
      *(ushort *)(&DAT_2000e0c8 + (iVar6 + 0x18) * 2) =
           (ushort)(1 << uVar5) | *(ushort *)(&DAT_2000e0c8 + (iVar8 + 0x18) * 2);
    }
  }
  else {
    uVar1 = ~(ushort)(1 << uVar4);
    DAT_2000e0f8 = DAT_2000e0f8 & uVar1;
    DAT_2000e0fa = uVar1 & DAT_2000e0fa;
    DAT_2000d364 = '\0';
  }
  DAT_2000e0f6 = (ushort)(((uVar7 & 0x3ff) >> 9) << uVar4) | DAT_2000e0f6 & ~(ushort)(1 << uVar4);
  return;
}



// ---- FUN_080126dc @ 080126dc

void FUN_080126dc(void)

{
  ushort uVar1;
  uint uVar2;
  
  uVar2 = (uint)DAT_2000d363;
  (&DAT_2000e0dc)[uVar2] = 0;
  uVar1 = ~(ushort)(1 << uVar2);
  DAT_2000e0f8 = DAT_2000e0f8 & uVar1;
  DAT_2000e0fa = uVar1 & DAT_2000e0fa;
  return;
}



// ---- FUN_08012708 @ 08012708

void FUN_08012708(uint param_1)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  undefined1 *puVar4;
  undefined1 *puVar5;
  
  uVar1 = (uint)DAT_2000d368;
  if (uVar1 != 0) {
    for (uVar3 = 0; (int)uVar3 < (int)uVar1; uVar3 = uVar3 + 1) {
      if ((byte)(&DAT_2000d369)[uVar3] == param_1) goto LAB_0801271c;
    }
    if (uVar1 != uVar3) {
LAB_0801271c:
      iVar2 = uVar1 - 1;
      if ((int)uVar3 < iVar2) {
        puVar4 = &DAT_2000d369 + uVar3;
        do {
          *puVar4 = puVar4[1];
          puVar5 = puVar4 + -0x2000d368;
          puVar4 = puVar4 + 1;
        } while ((int)puVar5 < iVar2);
      }
      DAT_2000d368 = (byte)iVar2;
      (&DAT_2000d368)[uVar1] = 0;
    }
  }
  return;
}



// ---- FUN_08012750 @ 08012750

int FUN_08012750(uint param_1)

{
  int iVar1;
  
  if (param_1 < 0x40) {
    param_1 = 0x40;
  }
  else if (0x3ff < param_1) {
    return 0x1800;
  }
  iVar1 = 0;
  for (; param_1 < 0x200; param_1 = (param_1 & 0x7fff) << 1) {
    iVar1 = iVar1 + 1;
  }
  return (uint)*(ushort *)(&UNK_0801a85e + (param_1 - 0x200) * 2) + iVar1 * -0xc00 + 0xc00;
}



// ---- FUN_08012790 @ 08012790

void FUN_08012790(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  uint uVar1;
  
  uVar1 = (uint)DAT_2000d372;
  if (uVar1 == 0) {
    if (DAT_2000d375 == 0xff) {
      uVar1 = 1 << DAT_2000d374 & 0xffff;
    }
    else {
      uVar1 = (1 << (uint)DAT_2000d375 | 1 << DAT_2000d374) & 0xffff;
    }
  }
  if (param_1 == 0) {
    DAT_2000d376 = 0xff;
    FUN_08001414(0,0,0xffff);
    FUN_08001414(2,0,uVar1,param_4);
    return;
  }
  FUN_08001414(0,0,uVar1);
  FUN_08001414(2,0,0,param_4);
  return;
}



// ---- FUN_080127f0 @ 080127f0

void FUN_080127f0(int param_1,int param_2,int param_3,undefined4 param_4)

{
  char cVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  
  uVar6 = (uint)DAT_2000e100;
  uVar4 = (uint)(byte)(&DAT_2000d377)[uVar6];
  if (param_2 < 3) {
    param_2 = param_2 + uVar4;
    param_1 = param_1 + -1;
  }
  iVar2 = (param_2 + -3) / (int)uVar4;
  param_1 = iVar2 + param_1;
  iVar2 = (param_2 + -3) - uVar4 * iVar2;
  cVar1 = (&DAT_0801ac5e)[iVar2 + (uint)(byte)(&DAT_2000d385)[uVar6]];
  iVar5 = cVar1 * 0x100;
  if (DAT_2000e0ff == uVar6) {
    iVar5 = iVar5 + ((int)(char)(&DAT_2000e118)[iVar2] << 8) / 100;
  }
  iVar2 = (int)DAT_2000e101;
  if (uVar6 == 0xd) {
    param_1 = -param_1;
  }
  iVar5 = iVar5 + iVar2 * 0x100 + param_1 * 0xc00;
  if (DAT_2000d393 == '\0') {
    uVar4 = iVar5 + 0x1800;
    if (0x47ff < (int)uVar4) {
      uVar4 = 0x4800;
    }
    uVar4 = (int)((uVar4 & ~((int)uVar4 >> 0x1f)) * 0x399) / 0x4800 + 0x33;
    FUN_08010764(0xc,uVar4 & 0xffff,&DAT_2000e0c4,0x4800,param_4);
    DAT_2000e3c4 = (undefined2)uVar4;
  }
  else {
    iVar3 = (uint)DAT_2000d398 + (iVar5 * DAT_2000d394) / 0xc00 + -3;
    uVar4 = iVar3 * 0x40d4 >> 0x10;
    if ((int)uVar4 < 1) {
      uVar4 = 1;
    }
    FUN_08010764(0xc,uVar4 & 0xffff,&DAT_2000e0c4,iVar3,param_4);
    DAT_2000e3c4 = (undefined2)uVar4;
  }
  if (param_3 != 0) {
    uVar4 = param_1 * 0xc + iVar2 + cVar1 + 0x3c;
    FUN_08016860(uVar4 & 0xff);
    DAT_2000d39a = (undefined1)uVar4;
  }
  DAT_2000d39c = (short)iVar5 + 0x3c00;
  return;
}



// ---- FUN_080128fc @ 080128fc

void FUN_080128fc(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 extraout_r2;
  short sVar1;
  
  if (DAT_2000d39e == '\0') {
    sVar1 = DAT_2000d39c;
  }
  else {
    sVar1 = DAT_2000d3a0;
  }
  sVar1 = sVar1 + DAT_2000d3a2;
  if (param_1 == 0) {
    FUN_08015838(0,sVar1);
    param_3 = extraout_r2;
  }
  FUN_08015838(1,DAT_2000d3a4 + DAT_2000d3a6 + sVar1,param_3,param_4);
  return;
}



// ---- FUN_0801293c @ 0801293c

void FUN_0801293c(void)

{
  bool bVar1;
  undefined4 in_r3;
  uint uVar2;
  
  if (DAT_2000d3a8 != '\0') {
    if (DAT_2000d3a8 != '\x01') {
      if (DAT_2000d3ad == '\0') {
        return;
      }
      FUN_0801261c();
      return;
    }
    if ((char)(&DAT_2000e0dc)[DAT_2000d363] < '\0') {
      uVar2 = 0;
      if (DAT_2000d366 != '\0') {
        uVar2 = (uint)(DAT_2000d365 == '\0');
      }
      if (((int)(uint)*(ushort *)(&DAT_2000e0c8 + (uVar2 + 0x18) * 2) >> (uint)DAT_2000d363) << 0x1f
          < 0) {
        bVar1 = false;
        goto LAB_080129b0;
      }
    }
    FUN_08011684();
    DAT_2000d3a8 = '\0';
    DAT_2000d3aa = 0;
  }
  if (DAT_2000d3ac != '\0') {
    FUN_080126dc();
    return;
  }
  if (-1 < (char)(&DAT_2000e0dc)[DAT_2000d363]) {
    return;
  }
  bVar1 = true;
LAB_080129b0:
  FUN_080127f0((((byte)(&DAT_2000e0dc)[DAT_2000d363] & 0x7f) >> 4) - 4,
               (byte)(&DAT_2000e0dc)[DAT_2000d363] & 0xf,0,&DAT_2000e0c4 + DAT_2000d363,in_r3);
  FUN_080128fc(0);
  if (bVar1) {
    FUN_080116d8();
    DAT_2000d3a8 = '\x01';
    DAT_2000d3ae = 0x14;
  }
  return;
}



// ---- FUN_080129ec @ 080129ec

undefined4 FUN_080129ec(undefined4 param_1,undefined4 param_2,uint param_3)

{
  undefined4 uVar1;
  
  if (param_3 < DAT_2000d3a8) {
    uVar1 = 0;
  }
  else {
    if (DAT_2000d3a8 != 0) {
      FUN_08011684();
      if (DAT_2000d39a != -1) {
        FUN_08016880();
        DAT_2000d39a = -1;
      }
    }
    DAT_2000d362 = (char)param_1 + '\x04';
    DAT_2000d367 = 0xff;
    uVar1 = 1;
    DAT_2000d3a8 = (byte)param_3;
    DAT_2000d361 = (undefined1)param_2;
    DAT_2000d364 = 1;
    FUN_080127f0(param_1,param_2,param_3 == 0x11);
    FUN_080128fc(0);
    FUN_080116d8();
    if (((DAT_2000d3af != '\0') && (DAT_2000d3ad != '\0')) && (DAT_2000d3b0 < 0x24)) {
      FUN_0801261c();
    }
  }
  return uVar1;
}



// ---- FUN_08012b18 @ 08012b18

void FUN_08012b18(int param_1)

{
  param_1 = param_1 * 0x300;
  FUN_080004e8(&DAT_20008000 + param_1);
  *(undefined4 *)(&DAT_20008000 + param_1) = 0x44485450;
  *(undefined4 *)(&DAT_200082fc + param_1) = 0x54465450;
  *(undefined2 *)(&DAT_20008030 + param_1) = 0xffff;
  (&DAT_2000803b)[param_1] = 0xff;
  DAT_2000d3b2 = FUN_080125fc();
  return;
}



// ---- FUN_08012b60 @ 08012b60

void FUN_08012b60(undefined2 param_1)

{
  DAT_2000d3b4 = param_1;
  return;
}



// ---- FUN_08012b6c @ 08012b6c

ushort FUN_08012b6c(void)

{
  return DAT_2000d3b4 | DAT_2000d3aa;
}



// ---- FUN_08012b80 @ 08012b80

void FUN_08012b80(uint param_1)

{
  undefined1 uVar1;
  uint uVar2;
  
  if (DAT_2000d3b6 == param_1) {
    return;
  }
  uVar2 = DAT_2000d3b6 - 0x14 & 0xff;
  if ((uVar2 < 0x18) && ((~(0xe10001U >> uVar2) & 1) == 0)) {
    FUN_08001414(2,0);
  }
  if (((DAT_2000d3b6 == 0x26) && (DAT_2000d3af != '\0')) &&
     (FUN_080013c8(1,DAT_2000d363,0), DAT_2000d363 != DAT_2000d3b7)) {
    FUN_080013c8(1,DAT_2000d3b7,0);
  }
  uVar1 = (undefined1)param_1;
  if (param_1 == 0x26) {
    FUN_08001414(0,0,DAT_2000e0f4);
    if (DAT_2000d3af == '\0') {
      DAT_2000d3b6 = uVar1;
      return;
    }
    FUN_080013c8(1,DAT_2000d363);
    if (DAT_2000d363 == DAT_2000d3b7) {
      DAT_2000d3b6 = uVar1;
      return;
    }
    if ((int)((uint)DAT_2000e0fc << 0x13) < 0) {
      FUN_080013c8(1);
      DAT_2000d3b6 = uVar1;
      return;
    }
    DAT_2000d3b6 = uVar1;
    return;
  }
  if (param_1 < 0x27) {
    if ((param_1 == 0x14) || (param_1 == 0x24)) {
      DAT_2000d376 = 0xff;
      FUN_08012790(0);
      DAT_2000d3b6 = uVar1;
      return;
    }
    if (param_1 != 0) {
      return;
    }
  }
  else {
    if (param_1 == 0x29) {
      FUN_08001414(0,0,0xfffc);
      FUN_080013c8(2,DAT_2000e100 + 2,1);
      DAT_2000d3b6 = uVar1;
      return;
    }
    if (0x29 < param_1) {
      if (param_1 == 0x2a) {
        FUN_08001414(0,0,0x7ff8);
        FUN_080013c8(2,DAT_2000e101 + '\x03',1);
        DAT_2000d3b6 = uVar1;
        return;
      }
      if (param_1 == 0x2b) {
        FUN_08001414(0,0,(1 << ((byte)(&DAT_2000d377)[DAT_2000e100] + 3 & 0xff)) - 8U & 0xffff);
        FUN_080013c8(2,DAT_2000d3b8 + '\x03',1);
        DAT_2000d3b6 = uVar1;
        return;
      }
      return;
    }
    if (param_1 != 0x28) {
      return;
    }
  }
  DAT_2000d3b6 = uVar1;
  FUN_08010d20();
  DAT_2000d3b6 = uVar1;
  return;
}



// ---- FUN_08012cc8 @ 08012cc8

void FUN_08012cc8(undefined1 param_1)

{
  if (((DAT_2000d3af == '\0') && (DAT_2000d3ad != '\0')) && (DAT_2000d365 == '\0')) {
    FUN_08012250();
  }
  DAT_2000d3aa = 0;
  FUN_080129ec((int)DAT_2000d3b9,param_1,0x11);
  if (DAT_2000d365 == '\0') {
    return;
  }
  FUN_0801261c();
  return;
}



// ---- FUN_08012d98 @ 08012d98

void FUN_08012d98(int param_1)

{
  if (param_1 == 0) {
    DAT_2000e0fc = DAT_2000e0fc & 0xfdff;
    return;
  }
  DAT_2000e0fc = DAT_2000e0fc | 0x200;
  return;
}



// ---- FUN_08012db4 @ 08012db4

void FUN_08012db4(int param_1)

{
  if (param_1 != 0) {
    DAT_2000e0fc = DAT_2000e0fc | 0x400;
    return;
  }
  DAT_2000e0fc = DAT_2000e0fc & 0xfbff;
  if ((DAT_2000d366 != '\0') && (DAT_2000d366 = '\0', 0xf < DAT_2000d3a8)) {
    DAT_2000d364 = 1;
  }
  return;
}



// ---- FUN_08012de8 @ 08012de8

void FUN_08012de8(int param_1)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  
  if (param_1 == 0) {
    DAT_2000e0fc = DAT_2000e0fc & 0xf7ff;
  }
  else {
    DAT_2000e0fc = DAT_2000e0fc | 0x800;
    uVar1 = FUN_08014504(0);
    iVar4 = ((uVar1 & 0xff) * 0x4c >> 8) + 0x4c;
    iVar2 = (((uVar1 & 0xffff) >> 8) * 0x26 >> 8) + 0x33;
    uVar3 = (0xff - iVar4) - iVar2 & 0xffff;
    uVar5 = uVar3 >> 1;
    DAT_2000d3ba = (char)iVar4;
    DAT_2000d3bb = DAT_2000d3ba + (char)iVar2;
    DAT_2000d3bc = DAT_2000d3bb + (char)uVar5 +
                   (char)(((uVar1 & 0xffffff) >> 0x10) * (uVar3 - uVar5) >> 8);
  }
  return;
}



// ---- FUN_08012e50 @ 08012e50

void FUN_08012e50(int param_1)

{
  if ((DAT_2000e0fc & 0x1000) == 0) {
    if (param_1 != 0) {
      DAT_2000e0fc = DAT_2000e0fc | 0x1000;
      FUN_08014418(1);
      DAT_2000d3b7 = DAT_2000d363;
    }
  }
  else if (param_1 == 0) {
    DAT_2000e0fc = DAT_2000e0fc & 0xefff;
    FUN_08014418();
    return;
  }
  return;
}



// ---- FUN_08012e90 @ 08012e90

void FUN_08012e90(void)

{
  if (DAT_2000e0f4 == -1) {
    if (DAT_2000d3be != 0) {
      DAT_2000e0f4 = DAT_2000d3be;
      goto LAB_08012eb2;
    }
  }
  DAT_2000d3be = DAT_2000e0f4;
  DAT_2000e0f4 = -1;
LAB_08012eb2:
  FUN_080125fc();
  return;
}



// ---- FUN_08012ed8 @ 08012ed8

void FUN_08012ed8(void)

{
  int iVar1;
  
  iVar1 = 0;
  do {
    if (*(short *)((int)&DAT_2000e104 + iVar1) != 0) goto LAB_08012f00;
    iVar1 = iVar1 + 2;
  } while (iVar1 != 0x14);
  if (DAT_2000d3c0 != '\0') {
    FUN_080004b8(&DAT_2000e104,&DAT_2000d3c2);
    return;
  }
LAB_08012f00:
  FUN_080004b8(&DAT_2000d3c2,&DAT_2000e104,0x14);
  DAT_2000d3c0 = 1;
  FUN_080004e8(&DAT_2000e104,0x14);
  return;
}



// ---- FUN_08012f2c @ 08012f2c

void FUN_08012f2c(void)

{
  char cVar1;
  
  cVar1 = DAT_2000e0ff;
  if (DAT_2000e100 == DAT_2000e0ff) {
    DAT_2000d3b2 = DAT_2000e100;
    DAT_2000e0ff = -1;
  }
  else if ((DAT_2000d3b2 == DAT_2000e100) && (DAT_2000e0ff == -1)) {
    DAT_2000e0ff = DAT_2000d3b2;
    DAT_2000d3b2 = cVar1;
  }
  return;
}



// ---- FUN_08012f68 @ 08012f68

void FUN_08012f68(void)

{
  char cVar1;
  int iVar2;
  undefined1 *puVar3;
  uint uVar4;
  
  if (DAT_2000d3d6 != '\0') {
    iVar2 = 0;
    do {
      if ((char)(&DAT_2000e0dc)[iVar2] < '\0') goto LAB_08013040;
      iVar2 = iVar2 + 1;
    } while (iVar2 != 0x10);
    if (DAT_2000e0f4 == -1) {
      iVar2 = 0;
      do {
        if (*(short *)((int)&DAT_2000e104 + iVar2) != 0) goto LAB_08013040;
        iVar2 = iVar2 + 2;
      } while (iVar2 != 0x14);
      if (DAT_2000e100 != DAT_2000e0ff) {
        FUN_080004b8(&DAT_2000e0dc,&DAT_2000d3dc,0x20);
        if (DAT_2000d3c0 == '\0') {
          FUN_080004e8(&DAT_2000e104,0x14);
        }
        else {
          FUN_080004b8(&DAT_2000e104,&DAT_2000d3c2,0x14);
        }
        cVar1 = DAT_2000e0ff;
        DAT_2000e0f4 = DAT_2000d3be;
        if (DAT_2000d3be == 0) {
          DAT_2000e0f4 = -1;
        }
        DAT_2000e100 = DAT_2000d3d7;
        if ((DAT_2000d3b2 == DAT_2000d3d7) && (DAT_2000e0ff == -1)) {
          DAT_2000e0ff = DAT_2000d3b2;
          DAT_2000d3b2 = cVar1;
        }
        DAT_2000e101 = DAT_2000d3d8;
        DAT_2000e0fc = DAT_2000d3da;
        DAT_2000d3d6 = 0;
        goto LAB_08013010;
      }
    }
  }
LAB_08013040:
  FUN_080004b8(&DAT_2000d3dc,&DAT_2000e0dc,0x20);
  FUN_080004b8(&DAT_2000d3c2,&DAT_2000e104,0x14);
  DAT_2000d3be = DAT_2000e0f4;
  DAT_2000d3c0 = '\x01';
  FUN_080004e8(&DAT_2000e0dc,0x20);
  FUN_080004e8(&DAT_2000e104,0x14);
  DAT_2000d3d8 = DAT_2000e101;
  DAT_2000d3b2 = DAT_2000e0ff;
  DAT_2000e0f4 = -1;
  DAT_2000e0ff = -1;
  DAT_2000d3d7 = DAT_2000e100;
  DAT_2000e100 = '\0';
  DAT_2000e101 = 0;
  DAT_2000d3da = DAT_2000e0fc;
  DAT_2000e0fc = 0x1000;
  DAT_2000d3d6 = 1;
LAB_08013010:
  FUN_08011544(DAT_2000e0fc & 0x1e00);
  FUN_08014418(DAT_2000e0fc & 0x1000);
  FUN_08012de8(DAT_2000e0fc & 0x800);
  FUN_080125fc();
  uVar4 = 0;
  puVar3 = &DAT_2000d40c;
  do {
    *puVar3 = 0;
    if (puVar3[1] != '\x01') {
      FUN_08014078(uVar4 & 0xff,*(undefined4 *)(puVar3 + 4));
      puVar3[1] = 1;
    }
    uVar4 = uVar4 + 1;
    puVar3 = puVar3 + 0x24;
  } while (uVar4 != 10);
  DAT_2000d574 = 0;
  return;
}



// ---- FUN_080130c8 @ 080130c8

void FUN_080130c8(uint param_1)

{
  if (DAT_2000e0f4 != param_1) {
    DAT_2000e0f4 = DAT_2000e0f4 ^ (ushort)param_1;
    FUN_080125fc();
    if (DAT_2000d3b6 == '&') {
      FUN_08001414(0,0,DAT_2000e0f4);
      return;
    }
  }
  return;
}



// ---- FUN_080130fc @ 080130fc

void FUN_080130fc(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  if ((int)param_1 < 0xe) {
    DAT_2000e100 = (undefined1)param_1;
    if (DAT_2000d3b6 == ')') {
      FUN_08001414(2,0,0,&DAT_2000e0c4,param_4);
      FUN_080013c8(2,(param_1 & 0xff) + 2 & 0xff,1);
    }
    DAT_2000d3b8 = 0;
  }
  return;
}



// ---- FUN_0801313c @ 0801313c

void FUN_0801313c(uint param_1)

{
  if ((int)param_1 < (int)(uint)(byte)(&DAT_2000d377)[DAT_2000e100]) {
    DAT_2000d3b8 = (undefined1)param_1;
    if (DAT_2000d3b6 == '+') {
      FUN_08001414(2,0);
      FUN_080013c8(2,(param_1 & 0xff) + 3 & 0xff,1);
      return;
    }
  }
  return;
}



// ---- FUN_08013180 @ 08013180

void FUN_08013180(undefined1 param_1)

{
  uint uVar1;
  bool bVar2;
  
  if (DAT_2000d3b8 < (byte)(&DAT_2000d377)[DAT_2000e100]) {
    if ((uint)DAT_2000e0ff != (uint)DAT_2000e100) {
      DAT_2000e0ff = DAT_2000e100;
      DAT_2000d3b2 = 0xff;
      FUN_080004e8(&DAT_2000e118,0xc);
    }
    uVar1 = (uint)DAT_2000d3b8;
    bVar2 = DAT_2000d3a8 == '\x11';
    (&DAT_2000e118)[uVar1] = param_1;
    if (bVar2) {
      FUN_080127f0((int)DAT_2000d3b9,uVar1 + 3,0);
      FUN_080128fc(0);
      return;
    }
  }
  return;
}



// ---- FUN_080131e8 @ 080131e8

void FUN_080131e8(int param_1)

{
  if (param_1 < 0xc) {
    DAT_2000e101 = (undefined1)param_1;
    if (DAT_2000d3b6 == '*') {
      FUN_08001414(2,0);
      FUN_080013c8(2,param_1 + 3U & 0xff,1);
      return;
    }
  }
  return;
}



// ---- FUN_08013224 @ 08013224

void FUN_08013224(uint param_1)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  
  cVar1 = DAT_2000d39e;
  if (param_1 < 0x50) {
    DAT_2000d39e = 0;
    if (cVar1 == '\0') {
      return;
    }
  }
  else {
    DAT_2000d39e = 1;
    if (DAT_2000d393 == '\0') {
      uVar3 = param_1 + 0x18 & 0xffff;
      if (uVar3 < 0xe6) {
        uVar3 = 0xe6;
      }
      uVar3 = ((uVar3 - 0xe6 & 0xffff) * 0x4800) / 0xe34;
      if (0x47ff < uVar3) {
        uVar3 = 0x4800;
      }
      DAT_2000d3a0 = (short)uVar3 + 0x2400;
    }
    else {
      iVar2 = (int)((param_1 - DAT_2000d398) * 0xc00) / DAT_2000d394 + 0x3c00;
      if (0x6bff < iVar2) {
        iVar2 = 0x6c00;
      }
      if (iVar2 < 0x2400) {
        iVar2 = 0x2400;
      }
      DAT_2000d3a0 = (short)iVar2;
    }
  }
  FUN_080128fc(0);
  return;
}



// ---- FUN_080132b0 @ 080132b0

undefined4 FUN_080132b0(void)

{
  return 0x50;
}



// ---- FUN_080132b4 @ 080132b4

void FUN_080132b4(void)

{
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  undefined4 in_r3;
  
  DAT_2000d3a6 = FUN_08012750();
  FUN_080128fc(1,extraout_r1,extraout_r2,in_r3);
  return;
}



// ---- FUN_080132d0 @ 080132d0

void FUN_080132d0(void)

{
  byte bVar1;
  uint uVar2;
  char cVar3;
  uint uVar4;
  uint uVar5;
  
  uVar5 = 0;
  do {
    uVar4 = (int)(uint)DAT_2000e0f4 >> (uVar5 & 0xff) & 1;
    cVar3 = (char)uVar4;
    if (((uVar4 != 0) && (bVar1 = (&DAT_2000e0dc)[uVar5], bVar1 != 0)) &&
       (uVar4 = FUN_08014504(0), (uVar4 & 0x80) != 0)) {
      uVar2 = (uVar4 & 0xffff) >> 8;
      if (0x9f < uVar2) {
        if (uVar2 < 0xe0) {
          cVar3 = '\x02';
        }
        else {
          cVar3 = '\x03';
        }
      }
      if (((bVar1 & 0xf) == 0xf) || (((bVar1 & 0xf) != 0 && ((int)(uVar4 << 0xf) < 0)))) {
        cVar3 = -cVar3;
      }
      (&DAT_2000e0dc)[uVar5] = cVar3 + (&DAT_2000e0dc)[uVar5];
    }
    uVar5 = uVar5 + 1;
  } while (uVar5 != 0x10);
  return;
}



// ---- FUN_08013330 @ 08013330

void FUN_08013330(void)

{
  byte bVar1;
  uint uVar2;
  uint uVar3;
  
  uVar2 = (uint)DAT_2000e0f4;
  uVar3 = 0;
  do {
    bVar1 = FUN_08014504(0);
    if (bVar1 < 0x40) {
      uVar2 = (uVar2 ^ 1 << (uVar3 & 0xff)) & 0xffff;
    }
    uVar3 = uVar3 + 1;
  } while (uVar3 != 0x10);
  if (uVar2 == 0) {
    uVar3 = FUN_08014504(0);
    uVar2 = 1 << (uVar3 & 0xf) & 0xffff;
  }
  DAT_2000e0f4 = (ushort)uVar2;
  if (DAT_2000d3b6 == '&') {
    FUN_08001414(0,0,uVar2);
  }
  FUN_080125fc();
  return;
}



// ---- FUN_08013390 @ 08013390

void FUN_08013390(void)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  
  for (iVar4 = 0; iVar4 < (int)(uint)(byte)(&DAT_2000d377)[DAT_2000e100]; iVar4 = iVar4 + 1) {
    uVar1 = FUN_08014504(0);
    if ((uVar1 & 0x80) != 0) {
      uVar1 = (uVar1 & 0xffff) >> 8;
      if (uVar1 < 0x80) {
        iVar2 = 0x7f - uVar1;
      }
      else {
        iVar2 = uVar1 - 0x80;
      }
      uVar3 = (uint)(iVar2 * iVar2 * 0x3c) / 0x3f01;
      if (uVar1 < 0x80) {
        uVar3 = -uVar3;
      }
      iVar2 = (int)(char)(&DAT_2000e118)[iVar4] + uVar3;
      if (iVar2 < -100) {
        iVar2 = -100;
      }
      if (99 < iVar2) {
        iVar2 = 100;
      }
      (&DAT_2000e118)[iVar4] = (char)iVar2;
    }
  }
  DAT_2000e0ff = DAT_2000e100;
  DAT_2000d3b2 = 0xff;
  return;
}



// ---- FUN_08013410 @ 08013410

undefined1 FUN_08013410(void)

{
  return (&DAT_2000d377)[DAT_2000e100];
}



// ---- FUN_0801346c @ 0801346c

void FUN_0801346c(void)

{
  undefined4 in_r3;
  
  if (DAT_2000d3ad == '\0') {
    if ((DAT_2000d375 == -1) && (DAT_2000d372 == 0)) {
      DAT_2000d3ad = '\x01';
      if (DAT_2000d3af == '\0') {
        FUN_080013c8(2,0x25,1,in_r3);
        return;
      }
      FUN_080013c8(0,0x25,1);
      if (0xf < DAT_2000d3a8) {
        DAT_2000d364 = 1;
      }
    }
  }
  else {
    DAT_2000d3ad = '\0';
    FUN_080013c8(2,0x25,0);
    FUN_080013c8(0,0x25,0);
    if (DAT_2000d3af != '\0') {
      FUN_080142d8();
      return;
    }
  }
  return;
}



// ---- FUN_080134d8 @ 080134d8

undefined1 FUN_080134d8(void)

{
  return DAT_2000d3b0;
}



// ---- FUN_080134e4 @ 080134e4

undefined1 FUN_080134e4(void)

{
  return DAT_2000d3b7;
}



// ---- FUN_080134f0 @ 080134f0

undefined1 FUN_080134f0(void)

{
  return DAT_2000d3ad;
}



// ---- FUN_080134fc @ 080134fc

undefined1 FUN_080134fc(void)

{
  return DAT_2000d3af;
}



// ---- FUN_08013508 @ 08013508

undefined1 FUN_08013508(void)

{
  return DAT_2000d366;
}



// ---- FUN_08013514 @ 08013514

void FUN_08013514(void)

{
  bool bVar1;
  char cVar2;
  short sVar3;
  int iVar4;
  
  if (DAT_2000d3a8 == '\x01') {
    iVar4 = 1;
    if ((DAT_2000d366 != '\0') && (iVar4 = 0, DAT_2000d365 != '\0')) {
      iVar4 = 1;
    }
    if (-1 < ((int)(uint)*(ushort *)(&DAT_2000e0c8 + (iVar4 + 0x18) * 2) >> DAT_2000d363) << 0x1f) {
      if (DAT_2000d3ae != '\0') {
        DAT_2000d3ae = DAT_2000d3ae + -1;
      }
      cVar2 = DAT_2000d3ae;
      if ((-1 < (int)((uint)DAT_2000e0fc << 0x16)) && (DAT_2000d3ae == '\0')) {
        FUN_08011684();
        DAT_2000d3a8 = cVar2;
      }
    }
  }
  iVar4 = 0;
  do {
    if (*(int *)((int)&DAT_2000d414 + iVar4) != 0) {
      *(int *)((int)&DAT_2000d414 + iVar4) = *(int *)((int)&DAT_2000d414 + iVar4) + -1;
    }
    iVar4 = iVar4 + 0x24;
  } while (iVar4 != 0x168);
  if (DAT_2000d578 != 0) {
    sVar3 = DAT_2000d578 + -1;
    bVar1 = DAT_2000d578 == 1;
    DAT_2000d578 = sVar3;
    if (bVar1) {
      if (DAT_2000d576 == '\0') {
        FUN_08014024();
        return;
      }
      FUN_0801068c(0,0);
      return;
    }
  }
  return;
}



// ---- FUN_08013570 @ 08013570

void FUN_08013570(int param_1)

{
  uint uVar1;
  undefined4 uVar2;
  ushort uVar3;
  bool bVar4;
  
  uVar1 = param_1 + DAT_2000d3b9;
  if (0 < (int)uVar1) {
    uVar1 = 1;
  }
  uVar1 = uVar1 | (int)uVar1 >> 0x1f;
  if ((int)DAT_2000d3b9 == uVar1) {
    return;
  }
  DAT_2000d3b9 = (char)uVar1;
  bVar4 = uVar1 != 0;
  uVar3 = DAT_2000d21c & 0xffcf;
  if ((int)uVar1 < 0) {
    uVar3 = uVar3 | 0x10;
    bVar4 = false;
    uVar2 = 1;
  }
  else {
    if (bVar4) {
      uVar3 = uVar3 | 0x20;
    }
    uVar2 = 0;
  }
  if ((uVar3 == DAT_2000d21c) ||
     (((DAT_2000d21c = uVar3, DAT_2000d20d != '\x13' && (DAT_2000d20d != '\0')) &&
      (DAT_2000d20d != '(')))) {
    return;
  }
  FUN_080013c8(0,4,uVar2);
  FUN_080013c8(0,5,bVar4,&DAT_2000d360);
  return;
}



// ---- FUN_08013594 @ 08013594

void FUN_08013594(void)

{
  DAT_2000d367 = 0xff;
  DAT_2000d3ac = 0;
  DAT_2000d365 = 1;
  DAT_2000d363 = 0;
  FUN_080013c8(2);
  if (DAT_2000d3a8 < 0x10) {
    return;
  }
  FUN_0801261c();
  return;
}



// ---- FUN_080135c4 @ 080135c4

void FUN_080135c4(void)

{
  if (DAT_2000d365 == '\0') {
    return;
  }
  if (DAT_2000d3a8 == '\x01') {
    FUN_08011684();
    DAT_2000d3a8 = '\0';
  }
  DAT_2000d365 = 0;
  FUN_080013c8(2,DAT_2000d363);
  return;
}



// ---- FUN_080135f4 @ 080135f4

void FUN_080135f4(int param_1)

{
  if (DAT_2000d365 != '\0') {
    if ((param_1 != 0) && (DAT_2000d3a8 < 0x10)) {
      FUN_0801293c();
    }
    FUN_080013c8(2,DAT_2000d363,0);
    DAT_2000d367 = DAT_2000d363;
    DAT_2000d363 = DAT_2000d363 + '\x01';
    if (DAT_2000d363 == '\x10') {
      DAT_2000d363 = '\0';
    }
    FUN_080013c8(2,DAT_2000d363,1);
    if ((param_1 != 0) && (0xf < DAT_2000d3a8)) {
      FUN_0801261c();
      return;
    }
  }
  return;
}



// ---- FUN_08013648 @ 08013648

void FUN_08013648(uint param_1)

{
  uint uVar1;
  
  uVar1 = (uint)DAT_2000d3a8;
  if (uVar1 == param_1) {
    FUN_08011684();
    if ((uVar1 == 0x11) && (DAT_2000d39a != -1)) {
      FUN_08016880();
      DAT_2000d39a = -1;
    }
    DAT_2000d3b1 = 0xff;
    DAT_2000d3a8 = 0;
    if (DAT_2000d365 != '\0') {
      FUN_080135f4();
      return;
    }
  }
  return;
}



// ---- FUN_0801368c @ 0801368c

void FUN_0801368c(void)

{
  byte bVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  bool bVar8;
  
  FUN_08013648(0x11);
  if (DAT_2000d368 == 0) {
    return;
  }
  bVar1 = (&DAT_2000d368)[DAT_2000d368];
  uVar5 = (uint)DAT_2000e100;
  iVar4 = (uint)bVar1 - (int)DAT_2000e101;
  if (uVar5 == 0xd) {
    iVar4 = 0x78 - iVar4;
  }
  if (uVar5 == 0xd) {
    uVar5 = 0;
  }
  uVar6 = (uint)(byte)(&DAT_2000d377)[uVar5];
  iVar2 = iVar4 / 0xc + -5;
  uVar3 = 0;
  while (((iVar4 % 0xc != (int)(char)(&DAT_0801ac5e)[uVar3 + (byte)(&DAT_2000d385)[uVar5]] &&
          (uVar7 = uVar3 + 1, uVar6 != uVar7)) &&
         ((int)(char)(&DAT_0801ac5e)[uVar7 + (byte)(&DAT_2000d385)[uVar5]] <= iVar4 % 0xc))) {
    uVar3 = uVar7;
  }
  uVar3 = uVar3 + 3;
  iVar4 = iVar2;
  if (iVar2 < -1) {
    do {
      if ((int)uVar3 < (int)uVar6) {
        iVar2 = -1;
        break;
      }
      iVar2 = iVar4 + 1;
      bVar8 = iVar4 != -2;
      uVar3 = uVar3 - uVar6;
      iVar4 = iVar2;
    } while (bVar8);
  }
  else if (1 < iVar2) {
    do {
      uVar5 = uVar6 + uVar3;
      if (0xf < (int)uVar5) {
        iVar2 = 1;
        goto LAB_08012ad0;
      }
      iVar2 = iVar2 + -1;
      uVar3 = uVar5;
    } while (iVar2 != 1);
    iVar2 = 1;
  }
LAB_08012ad0:
  FUN_080129ec((int)(char)iVar2,uVar3 & 0xff,0x10);
  DAT_2000d3b1 = bVar1;
  if (DAT_2000d365 == '\0') {
    return;
  }
  FUN_0801261c();
  return;
}



// ---- FUN_080136e8 @ 080136e8

void FUN_080136e8(void)

{
  if (DAT_2000d3a8 == '\x10') {
    FUN_08013648();
    DAT_2000d3b1 = 0xff;
  }
  FUN_080004e8(&DAT_2000d369,8);
  DAT_2000d368 = 0;
  return;
}



// ---- FUN_08013714 @ 08013714

void FUN_08013714(int param_1)

{
  if (param_1 == 0) {
    DAT_2000d3ac = 0;
  }
  else if ((DAT_2000d365 != '\0') || (DAT_2000d3af != '\0')) {
    DAT_2000d3ac = 1;
    if (DAT_2000d3a8 == '\x01') {
      FUN_08011684();
      DAT_2000d3a8 = '\0';
    }
    if (DAT_2000d365 != '\0') {
      FUN_080126dc();
      FUN_080135f4(0);
      return;
    }
    if (DAT_2000d3b0 < 0x24) {
      FUN_080126dc();
      return;
    }
  }
  return;
}



// ---- FUN_08013768 @ 08013768

void FUN_08013768(uint param_1)

{
  if (param_1 < 0x10) {
    FUN_080004b8(&DAT_2000e0c4,&DAT_20008000 + param_1 * 0x300);
    DAT_2000d374 = (undefined1)param_1;
  }
  DAT_2000d375 = 0xff;
  FUN_080004e8(&DAT_2000d3dc,0x20);
  FUN_080004e8(&DAT_2000d3c2,0x14);
  DAT_2000d3be = 0;
  DAT_2000d3c0 = 0;
  if (DAT_2000d3b6 == '\x14') {
    FUN_08012790(1);
  }
  FUN_08011544(DAT_2000e0fc & 0x1e00);
  FUN_08014418(DAT_2000e0fc & 0x1000);
  FUN_08012de8(DAT_2000e0fc & 0x800);
  return;
}



// ---- FUN_080137e8 @ 080137e8

int FUN_080137e8(int param_1)

{
  bool bVar1;
  byte bVar2;
  byte bVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  
  if (DAT_2000d3af == '\0') {
    return 0;
  }
  if (param_1 != 0) {
    DAT_2000d3ff = '\0';
  }
  if (DAT_2000d3ff != '\0') {
    return 0;
  }
  DAT_2000d3b0 = DAT_2000d3b0 + 1;
  if ((DAT_2000d400 != DAT_2000d3b0) && (param_1 == 0)) {
    if (DAT_2000d3a8 == 1) {
      iVar4 = 1;
      if ((DAT_2000d366 != '\0') && (iVar4 = 0, DAT_2000d365 != '\0')) {
        iVar4 = 1;
      }
      if (-1 < ((int)(uint)*(ushort *)(&DAT_2000e0c8 + (iVar4 + 0x18) * 2) >> DAT_2000d363) << 0x1f)
      {
        if ((int)((uint)DAT_2000e0fc << 0x16) < 0) {
          if (DAT_2000d3b0 < 0x3c) goto LAB_08013b14;
        }
        else if (DAT_2000d3b0 < 0x1e) goto LAB_08013b14;
        FUN_08011684();
        DAT_2000d3a8 = 0;
      }
    }
LAB_08013b14:
    FUN_08014230();
    if (DAT_2000d3b0 != 0x24) {
      return 1;
    }
    FUN_080013c8(1,DAT_2000d363,0);
    if (DAT_2000d363 == DAT_2000d3b7) {
      return 1;
    }
    if (DAT_2000d360 == '\x01') {
      FUN_080013c8(1,DAT_2000d3b7,0);
      return 1;
    }
    return 1;
  }
  DAT_2000d3b0 = DAT_2000d3fc;
  DAT_2000d3fc = 0;
  if (DAT_2000d363 < 0x10) {
    FUN_080013c8(1);
  }
  if ((DAT_2000d3b7 < 0x10) && (DAT_2000d363 != DAT_2000d3b7)) {
    FUN_080013c8(1,DAT_2000d3b7,0);
  }
  if (DAT_2000d3a8 == 0) {
    DAT_2000d3aa = 0;
  }
  FUN_080115e4();
  bVar2 = DAT_2000d3b7;
  if ((0xf < DAT_2000d3a8) && (DAT_2000d364 == '\0')) {
    DAT_2000d367 = DAT_2000d363;
  }
  if (DAT_2000d375 == -1) {
LAB_08013888:
    uVar6 = (uint)DAT_2000d363;
    if ((DAT_2000d365 == '\0') && ((int)((uint)DAT_2000e0fc << 0x14) < 0)) {
      if ((DAT_2000d3fd == '\0') && (bVar3 = FUN_08014504(), DAT_2000d3ba <= bVar3)) {
        if (bVar3 < DAT_2000d3bb) {
          iVar7 = 2;
          iVar4 = 1;
          goto LAB_08013a62;
        }
        if (DAT_2000d3bc <= bVar3) {
          iVar7 = 1;
          iVar4 = -1;
          goto LAB_08013a62;
        }
        if ((DAT_2000e0f4 != 0) && (-1 < ((int)(uint)DAT_2000e0f4 >> DAT_2000d363) << 0x1f))
        goto LAB_08013a5e;
      }
      else {
LAB_08013a5e:
        iVar7 = 1;
        iVar4 = 1;
LAB_08013a62:
        do {
          uVar6 = uVar6 + iVar4;
          if ((int)uVar6 < 0x10) {
            if (uVar6 == 0xffffffff) {
              uVar6 = 0xf;
            }
          }
          else {
            uVar6 = 0;
          }
        } while (((DAT_2000e0f4 != 0) && (-1 < ((int)(uint)DAT_2000e0f4 >> (uVar6 & 0xff)) << 0x1f))
                || (iVar7 = iVar7 + -1, iVar7 != 0));
      }
      DAT_2000d363 = (byte)uVar6;
      do {
        DAT_2000d3b7 = DAT_2000d3b7 + 1;
        if (DAT_2000d3b7 == 0x10) {
          if (DAT_2000d3fe == '\0') {
            if (DAT_2000d372 != 0) {
              DAT_2000d3fe = '\0';
              DAT_2000d3b7 = 0;
              DAT_2000d3fd = '\0';
              goto LAB_080138f4;
            }
            DAT_2000d3b7 = 0;
          }
          else {
            DAT_2000d3fe = DAT_2000d3fe + -1;
            DAT_2000d3b7 = 0;
          }
        }
        if (DAT_2000e0f4 == 0) {
          DAT_2000d3fd = (char)DAT_2000e0f4;
          goto LAB_0801398c;
        }
      } while (-1 < ((int)(uint)DAT_2000e0f4 >> (uint)DAT_2000d3b7) << 0x1f);
      DAT_2000d3fd = '\0';
      goto LAB_0801398c;
    }
    do {
      if (DAT_2000d366 == '\0') {
        uVar6 = uVar6 + 1 & 0xff;
        if (uVar6 == 0x10) {
          if ((DAT_2000d365 == '\0') && ((DAT_2000e0fc & 0x400) != 0)) {
            if (DAT_2000d3fe == '\0') {
              if (0xf < DAT_2000d3a8) {
                DAT_2000d364 = '\x01';
              }
              DAT_2000d366 = '\x01';
              uVar6 = 0xf;
              goto LAB_080138e0;
            }
            if (DAT_2000d372 == 0) goto LAB_08013b60;
          }
          else if (DAT_2000d372 == 0) {
LAB_08013b60:
            if (DAT_2000d3fe == '\0') {
              uVar6 = 0;
              DAT_2000d366 = '\0';
              goto LAB_080138e0;
            }
          }
          else if (DAT_2000d3fe == '\0') {
            DAT_2000d363 = 0x10;
            bVar1 = true;
            DAT_2000d366 = '\0';
            goto LAB_0801397c;
          }
          DAT_2000d3fe = DAT_2000d3fe + -1;
          uVar6 = 0;
        }
      }
      else if (uVar6 == 0) {
        if (0xf < DAT_2000d3a8) {
          DAT_2000d364 = '\x01';
        }
        if (DAT_2000d372 != 0) {
          DAT_2000d363 = 0;
          DAT_2000d366 = '\0';
          bVar1 = true;
          goto LAB_0801397c;
        }
        DAT_2000d366 = '\0';
      }
      else {
        uVar6 = uVar6 - 1 & 0xff;
      }
LAB_080138e0:
      DAT_2000d363 = (byte)uVar6;
      if (DAT_2000e0f4 == 0) {
        bVar1 = false;
        goto LAB_0801397c;
      }
    } while (((int)(uint)DAT_2000e0f4 >> uVar6 & 1U) == 0);
    bVar1 = false;
LAB_0801397c:
    DAT_2000d3b7 = DAT_2000d363;
    DAT_2000d3fd = '\0';
    if (!bVar1) goto LAB_0801398c;
  }
  else {
    if (DAT_2000d372 == 0) {
      FUN_08013768();
      goto LAB_08013888;
    }
    DAT_2000d374 = 0xf;
  }
LAB_080138f4:
  if (DAT_2000d372 != 0) {
    uVar6 = (uint)DAT_2000d374;
    uVar5 = uVar6 + 0x10;
    while (uVar6 = uVar6 + 1, uVar6 != 0x10) {
      if ((((int)(uint)DAT_2000d372 >> (uVar6 & 0xff)) << 0x1f < 0) || (uVar6 == uVar5))
      goto LAB_0801390a;
    }
    uVar6 = (uint)DAT_2000d401;
LAB_0801390a:
    FUN_08013768(uVar6);
    DAT_2000d402 = 1;
  }
  DAT_2000d3fd = '\0';
  DAT_2000d3fe = '\0';
  DAT_2000d366 = '\0';
  bVar3 = 0;
  do {
    DAT_2000d363 = bVar3;
    if (DAT_2000e0f4 == 0) break;
    bVar3 = DAT_2000d363 + 1;
  } while (-1 < ((int)(uint)DAT_2000e0f4 >> (uint)DAT_2000d363) << 0x1f);
  DAT_2000d3b7 = DAT_2000d363;
LAB_0801398c:
  FUN_080013c8(1,DAT_2000d363);
  if ((DAT_2000d363 != DAT_2000d3b7) && ((int)((uint)DAT_2000e0fc << 0x13) < 0)) {
    FUN_080013c8(1);
  }
  FUN_08014174(DAT_2000d3b7,DAT_2000d366);
  FUN_0801293c();
  iVar4 = FUN_080142fc(bVar2,DAT_2000d3b7,DAT_2000d366);
  if ((iVar4 == 0) || (DAT_2000d3ad == '\0')) {
    return 1;
  }
  FUN_0801346c();
  return iVar4;
}



// ---- FUN_08013c34 @ 08013c34

void FUN_08013c34(void)

{
  char cVar1;
  undefined4 in_r3;
  
  cVar1 = DAT_2000d3af;
  if (DAT_2000d3af == '\0') {
    return;
  }
  DAT_2000d3af = 0;
  FUN_080013c8(1,DAT_2000d363,0,cVar1,in_r3);
  FUN_080013c8(1,DAT_2000d3b7,0);
  if (DAT_2000d3a8 == '\x01') {
    DAT_2000d3a8 = '\0';
    FUN_08011684();
  }
  DAT_2000d3aa = 0;
  FUN_08011644(1);
  if (DAT_2000d375 != -1) {
    FUN_08013768();
  }
  if (DAT_2000d3ad != '\0') {
    FUN_0801346c();
    FUN_080142d8();
  }
  FUN_080143b0();
  FUN_080013c8(0,0x24);
  DAT_2000d600 = DAT_2000d600 & 0xfe;
  DAT_2000d5fc = 14400000;
  return;
}



// ---- FUN_08013cac @ 08013cac

void FUN_08013cac(void)

{
  DAT_2000d376 = 0xff;
  return;
}



// ---- FUN_08013cb8 @ 08013cb8

void FUN_08013cb8(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  undefined4 extraout_r1;
  undefined4 extraout_r1_00;
  undefined4 extraout_r1_01;
  undefined4 extraout_r1_02;
  undefined4 extraout_r2;
  undefined4 extraout_r2_00;
  undefined4 extraout_r2_01;
  undefined4 extraout_r2_02;
  uint uVar2;
  uint unaff_r7;
  
  if (DAT_2000d3ad != '\0') {
    FUN_0801346c();
    param_2 = extraout_r1;
    param_3 = extraout_r2;
  }
  uVar2 = (uint)DAT_2000d376;
  if ((uVar2 < 0x10) && (uVar2 != param_1)) {
    if ((int)param_1 < (int)uVar2) {
      unaff_r7 = uVar2;
    }
    if ((int)uVar2 < (int)param_1) {
      unaff_r7 = param_1;
    }
    if ((int)param_1 < (int)uVar2) {
      uVar2 = param_1;
    }
    bVar1 = (byte)uVar2;
    if (DAT_2000d402 == '\0') {
      if ((DAT_2000d372 == 0) || ((int)uVar2 < (int)(uint)DAT_2000d401)) {
        DAT_2000d401 = bVar1;
      }
      if (DAT_2000d3af == '\0') {
        FUN_08013768(uVar2);
        DAT_2000d402 = '\x01';
        param_2 = extraout_r1_00;
        param_3 = extraout_r2_00;
      }
      else {
        DAT_2000d375 = DAT_2000d401;
      }
    }
    else if ((int)uVar2 < (int)(uint)DAT_2000d401) {
      DAT_2000d401 = bVar1;
      if (DAT_2000d3af == '\0') {
        FUN_08013768(uVar2);
        param_2 = extraout_r1_01;
        param_3 = extraout_r2_01;
      }
    }
    DAT_2000d372 = (ushort)((1 << ((unaff_r7 + 1) - uVar2 & 0xff)) + -1 << (uVar2 & 0xff)) |
                   DAT_2000d372;
  }
  else {
    DAT_2000d372 = 0;
    DAT_2000d402 = '\0';
    if (DAT_2000d3af == '\0') {
      FUN_08013768(param_1);
      param_2 = extraout_r1_02;
      param_3 = extraout_r2_02;
    }
    else {
      DAT_2000d375 = (byte)param_1;
    }
  }
  DAT_2000d376 = (byte)param_1;
  FUN_08012790(1,param_2,param_3,param_4);
  return;
}



// ---- FUN_08013d68 @ 08013d68

void FUN_08013d68(uint param_1)

{
  FUN_080004b8(&DAT_20008000 + param_1 * 0x300,&DAT_2000e0c4);
  DAT_2000d374 = (undefined1)param_1;
  DAT_2000d404 = (ushort)(1 << (param_1 & 0xff)) | DAT_2000d404;
  DAT_2000d375 = 0xff;
  FUN_08012790();
  return;
}



// ---- FUN_08013daa @ 08013daa

byte FUN_08013daa(void)

{
  byte bVar1;
  
  if (DAT_2000d372 == 0) {
    bVar1 = DAT_2000d402;
  }
  else {
    bVar1 = 1;
  }
  return bVar1 & 1;
}



// ---- FUN_08013dc4 @ 08013dc4

void FUN_08013dc4(int param_1,int *param_2,undefined4 param_3)

{
  int iVar1;
  int *piVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  undefined1 *puVar6;
  int iVar7;
  undefined4 local_24;
  undefined4 uStack_20;
  
  DAT_2000d39c = 0x3c00;
  DAT_2000d372 = 0;
  DAT_2000d376 = 0xff;
  DAT_2000d39a = 0xff;
  DAT_2000d3b1 = 0xff;
  iVar3 = param_1;
  local_24 = param_2;
  uStack_20 = param_3;
  FUN_08011644(1);
  uVar4 = 0;
  uVar5 = 0xffffffff;
  iVar1 = 0;
  do {
    iVar7 = iVar1;
    if ((&DAT_0801ac5e)[uVar4] == '\0') {
      if (uVar5 != 0xffffffff) {
        iVar7 = iVar1 + 1;
        (&DAT_2000d385)[iVar1] = (char)uVar5;
        puVar6 = (undefined1 *)(uVar4 - (uVar5 & 0xff));
        (&DAT_2000d377)[iVar1] = (char)puVar6;
        if (iVar7 == 0xe) goto LAB_08013e12;
      }
      uVar5 = uVar4;
    }
    uVar4 = uVar4 + 1;
    iVar1 = iVar7;
  } while (uVar4 != 0x66);
  puVar6 = &DAT_2000d385;
  for (; iVar7 < 0xe; iVar7 = iVar7 + 1) {
    (&DAT_2000d385)[iVar7] = 0;
    (&DAT_2000d377)[iVar7] = 0xc;
  }
LAB_08013e12:
  if (param_1 != 0) {
    iVar1 = FUN_08017d5e(0x20000000,&DAT_0801b8fc,puVar6,iVar7,iVar3);
    if (iVar1 != 0) {
      uVar5 = 0;
      do {
        if (((uVar5 & 7) == 0) &&
           (iVar3 = FUN_08017dbc(0x20000000,&local_24,(int)register0x00000054 + -0x26), iVar3 == 0))
        {
          iVar1 = 0;
          goto LAB_08013ed8;
        }
        if ((*local_24 == 0x44485450) && (local_24[0xbf] == 0x54465450)) {
          FUN_080004b8(&DAT_20008000 + uVar5 * 0x300);
        }
        else {
          FUN_08012b18(uVar5);
        }
        uVar5 = uVar5 + 1;
        local_24 = local_24 + 0xc0;
      } while (uVar5 != 0x10);
      DAT_2000d404 = 0xffff;
    }
LAB_08013ed8:
    FUN_080004ea(0x20000000,0x8000,0);
    if (iVar1 != 0) goto LAB_08013ee8;
  }
  iVar1 = 0;
  do {
    piVar2 = (int *)FUN_080177b8(iVar1);
    if (((piVar2 == (int *)0x0) || (*piVar2 != 0x44485450)) || (piVar2[0xbf] != 0x54465450)) {
      FUN_08012b18(iVar1,piVar2);
    }
    else {
      FUN_080004b8(&DAT_20008000 + iVar1 * 0x300);
    }
    iVar1 = iVar1 + 1;
  } while (iVar1 != 0x10);
LAB_08013ee8:
  FUN_08013768(0);
  iVar1 = FUN_0801789c(0);
  iVar3 = FUN_0801789c(1);
  if (iVar1 == 0xffff) {
    if (iVar3 == 0xffff) {
      return;
    }
  }
  else if (iVar1 == iVar3) {
    return;
  }
  DAT_2000d398 = (short)iVar1;
  DAT_2000d394 = iVar3 - iVar1;
  DAT_2000d393 = 1;
  return;
}



// ---- FUN_08013f48 @ 08013f48

undefined * FUN_08013f48(void)

{
  return &DAT_2000e0c4;
}



// ---- FUN_08013f50 @ 08013f50

undefined2 FUN_08013f50(void)

{
  return DAT_2000d404;
}



// ---- FUN_08013f5c @ 08013f5c

void FUN_08013f5c(uint param_1)

{
  if ((int)param_1 < 0x10) {
    FUN_080004b8(&DAT_20008000 + param_1 * 0x300);
    DAT_2000d404 = (ushort)(1 << (param_1 & 0xff)) | DAT_2000d404;
    FUN_08001424(param_1 & 0xff,4);
    return;
  }
  return;
}



// ---- FUN_08013f98 @ 08013f98

void FUN_08013f98(undefined4 param_1)

{
  FUN_080004b8(&DAT_2000e0c4,param_1,0x300);
  FUN_08013768(0xff);
  return;
}



// ---- FUN_08013fb4 @ 08013fb4

void FUN_08013fb4(void)

{
  uint uVar1;
  
  uVar1 = (uint)DAT_2000d409 + (uint)DAT_2000d408;
  if (0xfe < uVar1) {
    uVar1 = 0xff;
  }
  DAT_2000d40a = (char)uVar1;
  return;
}



// ---- FUN_08013fcc @ 08013fcc

void FUN_08013fcc(uint param_1,int param_2,uint param_3,int param_4,int param_5)

{
  ushort uVar1;
  
  uVar1 = (ushort)(1 << (param_1 & 0xff));
  *(ushort *)(&DAT_2000e0c4 + (param_2 + 0x20) * 2) =
       *(ushort *)(&DAT_2000e0c4 + (param_2 + 0x20) * 2) | uVar1;
  for (; param_4 <= param_5; param_4 = param_4 + 1) {
    (&DAT_2000e124)[param_4 + (param_1 + param_2 * 0x10) * 4] = (char)((param_3 & 0x3ff) >> 2);
  }
  (&DAT_2000d40c)[param_2 * 0x24] = 2;
  DAT_2000d574 = uVar1 | DAT_2000d574;
  DAT_2000d3c0 = 0;
  return;
}



// ---- FUN_08014024 @ 08014024

void FUN_08014024(void)

{
  if (DAT_2000d576 == '\0') {
    FUN_0801068c(0,DAT_2000d40a);
  }
  DAT_2000d578 = 0;
  return;
}



// ---- FUN_08014078 @ 08014078

void FUN_08014078(uint param_1,uint param_2)

{
  short sVar1;
  int iVar2;
  uint extraout_r3;
  uint uVar3;
  
  if (param_1 < 10) {
    if ((&DAT_0801acc4)[param_1] != -1) {
      FUN_08010764((&DAT_0801acc4)[param_1],param_2 & 0xffff);
      return;
    }
    if (param_1 == 0) {
      DAT_2000d408 = (undefined1)((int)(param_2 * 0x111) >> 10);
      iVar2 = FUN_08013fb4();
      uVar3 = (uint)*(ushort *)(iVar2 + 0x170);
      if (uVar3 == 0) {
        FUN_08014024();
        uVar3 = extraout_r3;
      }
      DAT_2000d3a4 = FUN_08012750(param_2 + 0x40 & 0xffff);
      if (DAT_2000d39e == '\0') {
        sVar1 = DAT_2000d39c;
      }
      else {
        sVar1 = DAT_2000d3a0;
      }
      FUN_08015838(1,DAT_2000d3a2 + DAT_2000d3a6 + DAT_2000d3a4 + sVar1,sVar1,uVar3);
      return;
    }
    if (param_1 == 9) {
      uVar3 = (uint)DAT_2000d57c + (param_2 & 0xffff);
      if (0x3fe < uVar3) {
        uVar3 = 0x3ff;
      }
      DAT_2000d57a = (short)param_2;
      FUN_08016652(uVar3 << 0x16);
      FUN_0801068c(1,(uVar3 & 0x3ff) >> 2,0);
      return;
    }
  }
  return;
}



// ---- FUN_080140d8 @ 080140d8

void FUN_080140d8(int param_1,uint param_2,int param_3,undefined4 param_4)

{
  undefined1 uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  
  if (param_3 != 0) {
    FUN_08016810(param_1,(param_2 & 0x7ff) >> 3,param_3,param_4,param_1,param_2,param_3);
  }
  if ((DAT_2000d57e != '\0') && (iVar2 = FUN_080134fc(), iVar2 != 0)) {
    iVar2 = FUN_080134d8();
    iVar3 = FUN_080134e4();
    iVar4 = FUN_080134f0();
    if (iVar4 != 0) {
      iVar4 = param_1 * 0x24;
      if ((&DAT_2000d40c)[iVar4] == '\0') {
        if ((iVar3 < 0) || (0x23 < iVar2)) {
          (&DAT_2000d40c)[param_1 * 0x24] = 1;
        }
        else {
          FUN_08013fcc(iVar3,param_1,param_2,0,3);
          (&DAT_2000d40e)[iVar4] = (char)(iVar2 / 0x18);
          uVar1 = FUN_08013508();
          (&DAT_2000d40f)[iVar4] = uVar1;
        }
      }
    }
    (&DAT_2000d414)[param_1 * 9] = 400;
  }
  (&DAT_2000d410)[param_1 * 9] = param_2;
  (&DAT_2000d40d)[param_1 * 0x24] = 1;
  FUN_08014078(param_1,param_2);
  return;
}



// ---- FUN_08014174 @ 08014174

void FUN_08014174(uint param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  undefined *puVar1;
  int *piVar2;
  int *piVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  
  if (DAT_2000d57e != '\0') {
    if (param_2 != 0) {
      iVar5 = 3;
    }
    else {
      iVar5 = 0;
    }
    if (param_2 != 0) {
      iVar6 = -1;
    }
    else {
      iVar6 = 1;
    }
    piVar3 = &DAT_2000d424;
    uVar4 = 0;
    do {
      if (((char)piVar3[-6] == '\0') && (piVar3[-4] == 0)) {
        if (((uint)(ushort)(&DAT_2000e104)[uVar4] & 1 << (param_1 & 0xff)) == 0) {
          piVar3[-3] = -1;
          piVar3[-2] = -1;
          piVar3[-1] = -1;
          *piVar3 = -1;
          piVar3[1] = -1;
          if (*(char *)((int)piVar3 + -0x17) == '\x02') {
            FUN_08014078(uVar4 & 0xff,piVar3[-5]);
            *(undefined1 *)((int)piVar3 + -0x17) = 0;
          }
        }
        else {
          puVar1 = &DAT_2000e0c4 + uVar4 * 0x40 + iVar5 + param_1 * 4;
          piVar2 = piVar3 + -4;
          do {
            piVar2 = piVar2 + 1;
            *piVar2 = (uint)(byte)puVar1[0x60] << 2;
            puVar1 = puVar1 + iVar6;
          } while (piVar2 != piVar3);
          iVar7 = piVar3[-3];
          FUN_08014078(uVar4 & 0xff,iVar7,puVar1,piVar2,param_4);
          piVar3[1] = iVar7;
          *(undefined1 *)((int)piVar3 + -0x17) = 2;
        }
      }
      uVar4 = uVar4 + 1;
      piVar3 = piVar3 + 9;
    } while (uVar4 != 10);
  }
  return;
}



// ---- FUN_08014230 @ 08014230

void FUN_08014230(void)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  char *pcVar6;
  uint uVar7;
  int iVar8;
  
  if (DAT_2000d57e != '\0') {
    uVar1 = FUN_080134e4();
    iVar2 = FUN_080134d8();
    pcVar6 = &DAT_2000d40c;
    iVar8 = iVar2 / 0x18;
    uVar7 = 0;
    do {
      if ((*pcVar6 == '\x02') && (uVar4 = (uint)(byte)pcVar6[2], (int)uVar4 < iVar8)) {
        if (pcVar6[3] == '\0') {
          iVar5 = uVar4 + 1;
          iVar3 = 3;
        }
        else {
          iVar3 = 2 - uVar4;
          iVar5 = 0;
        }
        FUN_08013fcc(uVar1,uVar7 & 0xff,*(undefined4 *)(pcVar6 + 4),iVar5,iVar3);
        pcVar6[2] = (char)iVar8;
      }
      if ((*pcVar6 == '\0') && (*(int *)(pcVar6 + 8) == 0)) {
        iVar3 = *(int *)(pcVar6 + iVar8 * 4 + 0xc);
        if (iVar3 != -1) {
          iVar3 = ((iVar2 % 0x18) * (*(int *)(pcVar6 + iVar8 * 4 + 0x10) - iVar3)) / 0x18 + iVar3;
          if (*(int *)(pcVar6 + 0x1c) != iVar3) {
            FUN_08014078(uVar7 & 0xff,iVar3);
            *(int *)(pcVar6 + 0x1c) = iVar3;
            pcVar6[1] = '\x02';
          }
        }
      }
      uVar7 = uVar7 + 1;
      pcVar6 = pcVar6 + 0x24;
    } while (uVar7 != 10);
  }
  return;
}



// ---- FUN_080142d8 @ 080142d8

void FUN_080142d8(void)

{
  int iVar1;
  int iVar2;
  
  iVar1 = 0;
  do {
    iVar2 = iVar1 * 0x24;
    iVar1 = iVar1 + 1;
    (&DAT_2000d40c)[iVar2] = 0;
  } while (iVar1 != 10);
  DAT_2000d574 = 0;
  return;
}



// ---- FUN_080142fc @ 080142fc

bool FUN_080142fc(int param_1,uint param_2,int param_3)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  bool bVar4;
  uint uVar5;
  int iVar6;
  
  bVar4 = ((int)DAT_2000d574 >> (param_2 & 0xff) & 1U) != 0;
  if (bVar4) {
    DAT_2000d574 = 0;
  }
  uVar3 = 0;
  uVar5 = param_2;
  iVar6 = param_3;
  do {
    iVar2 = uVar3 * 0x24;
    if ((&DAT_2000d40c)[iVar2] == '\x02') {
      if (param_1 < 0) {
        if (bVar4) goto LAB_0801439a;
      }
      else {
        if ((&DAT_2000d40f)[iVar2] == '\0') {
          iVar1 = 3;
        }
        else {
          iVar1 = 0;
        }
        (&DAT_2000e124)[(param_1 + uVar3 * 0x10) * 4 + iVar1] =
             (char)((int)(&DAT_2000d410)[uVar3 * 9] >> 2);
        (&DAT_2000d40c)[iVar2] = 1;
        if (bVar4) {
LAB_0801439a:
          (&DAT_2000d40c)[iVar2] = 0;
        }
        else {
LAB_08014360:
          FUN_08013fcc(param_2,uVar3 & 0xff,(&DAT_2000d410)[uVar3 * 9],0,3,uVar5,iVar6);
          (&DAT_2000d40e)[iVar2] = 0;
          (&DAT_2000d40f)[iVar2] = param_3 != 0;
        }
      }
    }
    else {
      if (bVar4) goto LAB_0801439a;
      if ((&DAT_2000d40c)[iVar2] == '\x01') goto LAB_08014360;
    }
    uVar3 = uVar3 + 1;
    if (uVar3 == 10) {
      return bVar4;
    }
  } while( true );
}



// ---- FUN_080143b0 @ 080143b0

void FUN_080143b0(void)

{
  uint uVar1;
  
  uVar1 = 0;
  do {
    if ((&DAT_2000d40d)[uVar1 * 0x24] == '\x02') {
      FUN_08014078(uVar1 & 0xff,(&DAT_2000d410)[uVar1 * 9]);
      (&DAT_2000d40d)[uVar1 * 0x24] = 0;
    }
    uVar1 = uVar1 + 1;
  } while (uVar1 != 10);
  return;
}



// ---- FUN_08014418 @ 08014418

void FUN_08014418(int param_1)

{
  if (DAT_2000d57e == '\0') {
    if (param_1 != 0) {
      DAT_2000d57e = 1;
      return;
    }
  }
  else if (param_1 == 0) {
    DAT_2000d57e = 0;
    FUN_080143b0();
    return;
  }
  return;
}



// ---- FUN_0801443c @ 0801443c

void FUN_0801443c(ushort param_1)

{
  uint uVar1;
  
  uVar1 = (uint)param_1 + (uint)DAT_2000d57a;
  if (0x3fe < uVar1) {
    uVar1 = 0x3ff;
  }
  DAT_2000d57c = param_1;
  FUN_08016652(uVar1 << 0x16);
  FUN_0801068c(1,(uVar1 & 0x3ff) >> 2,0);
  return;
}



// ---- FUN_080144b4 @ 080144b4

void FUN_080144b4(undefined1 param_1)

{
  DAT_2000d409 = param_1;
  FUN_08013fb4();
  if (DAT_2000d578 == 0) {
    FUN_08014024();
    return;
  }
  return;
}



// ---- FUN_080144d0 @ 080144d0

void FUN_080144d0(void)

{
  DAT_2000d580 = 0x75bcd15;
  DAT_2000d584 = 0x159a55e5;
  DAT_2000d588 = 0x1f123bb5;
  DAT_2000d58c = 0x5491333;
  return;
}



// ---- FUN_08014504 @ 08014504

uint FUN_08014504(uint param_1)

{
  undefined4 uVar1;
  uint uVar2;
  
  uVar1 = DAT_2000d588;
  uVar2 = DAT_2000d580;
  DAT_2000d580 = DAT_2000d584;
  uVar2 = uVar2 ^ uVar2 << 0xb;
  DAT_2000d588 = DAT_2000d58c;
  DAT_2000d584 = uVar1;
  uVar2 = DAT_2000d58c ^ DAT_2000d58c >> 0x13 ^ uVar2 ^ uVar2 >> 8;
  DAT_2000d58c = uVar2;
  if (param_1 != 0) {
    uVar2 = uVar2 - param_1 * (uVar2 / param_1);
  }
  return uVar2;
}



// ---- FUN_0801453c @ 0801453c

void FUN_0801453c(int param_1)

{
  dword dVar1;
  uint uVar2;
  
  dVar1 = TIM10_CNT;
  uVar2 = dVar1 & 0xffff;
  do {
    do {
      FUN_08014bd4();
      dVar1 = TIM10_CNT;
    } while ((dVar1 - uVar2 & 0xffff) < 0x54);
    param_1 = param_1 + -1;
    uVar2 = uVar2 + 0x54 & 0xffff;
  } while (param_1 != 0);
  return;
}



// ---- FUN_08014564 @ 08014564

void FUN_08014564(void)

{
  DAT_424002a0 = 0;
  FUN_0801453c(4);
  return;
}



// ---- FUN_08014574 @ 08014574

void FUN_08014574(void)

{
  DAT_424102a0 = 1;
  FUN_0801453c(500);
  DAT_424102a0 = 0;
  FUN_0801453c(0x19);
  return;
}



// ---- FUN_08014594 @ 08014594

void FUN_08014594(uint param_1,int param_2)

{
  int iVar1;
  
  for (iVar1 = 0; iVar1 < param_2; iVar1 = iVar1 + 1) {
    DAT_424102a4 = (char)(param_1 >> 7);
    FUN_0801453c(2);
    DAT_424002a0 = 1;
    FUN_0801453c(4);
    param_1 = (param_1 & 0x7f) << 1;
    FUN_08014564();
  }
  return;
}



// ---- FUN_080145d8 @ 080145d8

void FUN_080145d8(undefined1 *param_1,int param_2)

{
  FUN_08010524();
  do {
    if (param_2 < 8) {
      FUN_08014594(*param_1,param_2);
      param_2 = 0;
    }
    else {
      FUN_08014594(*param_1,8);
      param_2 = param_2 + -8;
      param_1 = param_1 + 1;
    }
    FUN_0801453c(10);
  } while (param_2 != 0);
  FUN_08010514();
  return;
}



// ---- FUN_0801460e @ 0801460e

undefined4 FUN_0801460e(void)

{
  char cVar1;
  int iVar2;
  int iVar3;
  
  iVar2 = 50000;
  do {
    FUN_08014564();
    DAT_424002a0 = 1;
    iVar3 = 0;
    do {
      cVar1 = DAT_42410224;
      if (cVar1 != '\0') {
        iVar2 = 50000;
        do {
          FUN_08014564();
          cVar1 = DAT_42410224;
          if (cVar1 == '\0') {
            return 1;
          }
          FUN_08014564();
          iVar2 = iVar2 + -1;
        } while (iVar2 != 0);
        return 0;
      }
      iVar3 = iVar3 + 1;
      FUN_0801453c(1);
    } while (iVar3 != 4);
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  return 0;
}



// ---- FUN_08014668 @ 08014668

int FUN_08014668(undefined4 param_1)

{
  int iVar1;
  
  FUN_080145d8(&DAT_0801acce,0x42);
  FUN_080145d8(&DAT_0801acd7,0x6e);
  FUN_080145d8(&DAT_0801ace5,0x21);
  FUN_08010524();
  FUN_08014594(param_1,8);
  FUN_08014594(0xe0,3);
  FUN_080145d8(&DAT_0801aceb,0x6e);
  FUN_080145d8(&DAT_0801acf9,0x1b8);
  iVar1 = FUN_0801460e();
  if (iVar1 != 0) {
    FUN_080145d8(&DAT_0801ad30,0x28);
  }
  return iVar1;
}



// ---- FUN_080146d8 @ 080146d8

byte FUN_080146d8(void)

{
  byte bVar1;
  byte bVar2;
  int iVar3;
  
  iVar3 = 8;
  bVar2 = 0;
  do {
    FUN_08014564();
    DAT_424002a0 = 1;
    FUN_0801453c(4);
    bVar1 = DAT_42410224;
    iVar3 = iVar3 + -1;
    bVar2 = bVar1 | bVar2 << 1;
  } while (iVar3 != 0);
  return bVar2;
}



// ---- FUN_08014710 @ 08014710

void FUN_08014710(int param_1)

{
  FUN_08014564();
  DAT_424002a0 = 1;
  FUN_0801453c(4);
  if (param_1 == 2) {
    FUN_08014564();
    DAT_424002a0 = 1;
    FUN_0801453c(4);
    return;
  }
  return;
}



// ---- FUN_0801473c @ 0801473c

bool FUN_0801473c(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  FUN_080145d8(&DAT_0801acd7,0x6e,param_3,param_4,param_4);
  FUN_080145d8(&DAT_0801ad35,0xb);
  FUN_08014710(2);
  DAT_2000d590 = FUN_080146d8();
  FUN_08014710(1);
  FUN_080145d8(&DAT_0801ad37,0xc);
  FUN_08014710(2);
  DAT_2000d591 = FUN_080146d8();
  FUN_08014710(1);
  FUN_080145d8(&DAT_0801ad39,1);
  FUN_080145d8(&DAT_0801aceb,0x6e);
  return DAT_2000d590 == '\0';
}



// ---- FUN_080147ac @ 080147ac

undefined4 FUN_080147ac(int param_1)

{
  undefined1 uVar1;
  uint uVar2;
  
  FUN_080145d8(&DAT_0801acce,0x42);
  uVar2 = 0;
  do {
    FUN_080145d8(&DAT_0801ad3e,4);
    FUN_08010524();
    FUN_08014594((uVar2 & 0x7f) << 1,7);
    FUN_08014710(2);
    FUN_08010514();
    uVar1 = FUN_080146d8();
    *(undefined1 *)(param_1 + uVar2) = uVar1;
    FUN_08014710(1);
    uVar2 = uVar2 + 1;
    FUN_080145d8(&DAT_0801ad3f,1);
  } while (uVar2 != 0x80);
  FUN_080145d8(&DAT_0801aceb,0x6e);
  return 1;
}



// ---- FUN_08014814 @ 08014814

int FUN_08014814(void)

{
  int iVar1;
  
  FUN_080104bc();
  FUN_08010514();
  FUN_08014564();
  FUN_0801453c(16000);
  FUN_08014574();
  FUN_080145d8(&DAT_0801ad40,0x252);
  iVar1 = FUN_0801460e();
  if (iVar1 != 0) {
    FUN_080145d8(&DAT_0801ad30,0x28);
  }
  return iVar1;
}



// ---- FUN_08014854 @ 08014854

ushort FUN_08014854(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  short sVar1;
  ushort uVar2;
  int iVar3;
  
  FUN_080145d8(&DAT_0801ad8b,0x1a2,param_3,param_4,param_4);
  iVar3 = FUN_0801460e();
  uVar2 = 0;
  if (iVar3 != 0) {
    FUN_080145d8(&DAT_0801ad30,0x28);
    FUN_080145d8(&DAT_0801acd7,0x6e);
    FUN_080145d8(&DAT_0801ad35,0xb);
    FUN_08010514();
    FUN_08014710(2);
    sVar1 = FUN_080146d8();
    FUN_08014710(1);
    FUN_080145d8(&DAT_0801ad37,0xc);
    FUN_08010514();
    FUN_08014710(2);
    uVar2 = FUN_080146d8();
    FUN_08014710(1);
    FUN_080145d8(&DAT_0801ad39,1);
    FUN_080145d8(&DAT_0801aceb,0x6e);
    uVar2 = uVar2 | sVar1 << 8;
  }
  return uVar2;
}



// ---- FUN_080148e8 @ 080148e8

int FUN_080148e8(void)

{
  int iVar1;
  
  FUN_080145d8(&DAT_0801adc0,0x18c);
  iVar1 = FUN_0801460e();
  if (iVar1 != 0) {
    FUN_080145d8(&DAT_0801ad30,0x28);
  }
  return iVar1;
}



// ---- FUN_08014910 @ 08014910

undefined4 FUN_08014910(int param_1,int param_2)

{
  undefined1 uVar1;
  int iVar2;
  int iVar3;
  char *pcVar4;
  char *pcVar5;
  uint uVar6;
  undefined4 uVar7;
  uint uVar8;
  
  FUN_08014b70();
  iVar2 = FUN_08014814();
  if (iVar2 == 0) {
    uVar7 = 1;
  }
  else {
    iVar2 = FUN_08014854();
    DAT_2000e3c6 = (undefined2)iVar2;
    if (iVar2 == 0) {
      uVar7 = 2;
    }
    else if (iVar2 == 0xb5) {
      iVar2 = FUN_080148e8();
      if (iVar2 == 0) {
        uVar7 = 3;
      }
      else {
        uVar6 = 0;
        iVar2 = param_1;
        do {
          if ((uVar6 & 0xf) == 0) {
            FUN_08014b74((int)uVar6 >> 4);
          }
          FUN_080145d8(&DAT_0801acd7,0x6e);
          FUN_080145d8(&DAT_0801acce,0x42);
          FUN_08010524();
          uVar8 = 0;
          do {
            uVar1 = *(undefined1 *)(iVar2 + uVar8);
            FUN_08014594(0x90,4);
            FUN_08014594((uVar8 & 0x7f) << 1,7);
            FUN_08014594(uVar1,8);
            uVar8 = uVar8 + 1;
            FUN_08014594(0xe0,3);
          } while (uVar8 != 0x80);
          FUN_080145d8(&DAT_0801acd7,0x6e);
          FUN_080145d8(&DAT_0801ace5,0x21);
          FUN_08010524();
          FUN_08014594(uVar6 & 0xff,8);
          FUN_08014594(0xe0,3);
          FUN_080145d8(&DAT_0801aceb,0x6e);
          FUN_080145d8(&DAT_0801adf2,0x1b8);
          iVar3 = FUN_0801460e();
          if (iVar3 == 0) {
            uVar7 = 4;
            goto LAB_080149ec;
          }
          FUN_080145d8(&DAT_0801ad30,0x28);
          iVar3 = FUN_0801473c();
          if (iVar3 == 0) goto LAB_080149ea;
          uVar6 = uVar6 + 1;
          iVar2 = iVar2 + 0x80;
        } while (uVar6 != 0x40);
        FUN_08014b72();
        FUN_08014b74(0);
        uVar6 = 0;
        do {
          if ((uVar6 & 0xf) == 0) {
            FUN_08014b74((int)uVar6 >> 4);
          }
          iVar2 = FUN_08014668(uVar6 & 0xff);
          if (iVar2 == 0) {
            uVar7 = 6;
            goto LAB_080149ec;
          }
          iVar2 = FUN_0801473c();
          if (iVar2 == 0) goto LAB_080149ea;
          iVar2 = FUN_080147ac(param_2);
          if (iVar2 == 0) {
            uVar7 = 7;
            goto LAB_080149ec;
          }
          pcVar5 = (char *)(param_2 + -1);
          pcVar4 = (char *)(param_1 + uVar6 * 0x80);
          do {
            pcVar5 = pcVar5 + 1;
            if (*pcVar5 != *pcVar4) {
              uVar7 = 8;
              goto LAB_080149ec;
            }
            pcVar4 = pcVar4 + 1;
          } while (pcVar5 != (char *)(param_2 + 0x7f));
          uVar6 = uVar6 + 1;
        } while (uVar6 != 0x40);
        uVar7 = 0;
      }
    }
    else {
      uVar7 = 9;
    }
  }
LAB_080149ec:
  FUN_080104e8();
  FUN_08014574();
  return uVar7;
LAB_080149ea:
  uVar7 = 5;
  goto LAB_080149ec;
}



// ---- FUN_08014b70 @ 08014b70

void FUN_08014b70(void)

{
  return;
}



// ---- FUN_08014b72 @ 08014b72

void FUN_08014b72(void)

{
  return;
}



// ---- FUN_08014b74 @ 08014b74

void FUN_08014b74(int param_1)

{
  undefined1 *puVar1;
  int iVar2;
  
  if (param_1 != 0) {
    for (iVar2 = 0; iVar2 < param_1; iVar2 = iVar2 + 1) {
      FUN_08010764((&DAT_0801ae29)[iVar2],0x3ff);
    }
    if (param_1 == 4) {
      return;
    }
  }
  do {
    puVar1 = &DAT_0801ae29 + param_1;
    param_1 = param_1 + 1;
    FUN_08010764(*puVar1,0);
  } while (param_1 != 4);
  return;
}



// ---- FUN_08014bac @ 08014bac

void FUN_08014bac(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 extraout_r2;
  
  DAT_2000d592 = (undefined1)param_1;
  if (param_1 == 2) {
    FUN_08010764(5,0x3ff);
    FUN_08010764(4,0x3ff,extraout_r2,param_4);
    return;
  }
  return;
}



// ---- FUN_08014bd4 @ 08014bd4

void FUN_08014bd4(void)

{
  ushort uVar1;
  dword dVar2;
  undefined4 uVar3;
  
  dVar2 = TIM10_CNT;
  uVar1 = (ushort)dVar2;
  if (41999 < (dVar2 & 0xffff) - (uint)DAT_2000d594) {
    DAT_2000d596 = DAT_2000d596 + 1;
    DAT_2000d594 = uVar1;
    if (DAT_2000d592 == '\0') {
      if (1000 < DAT_2000d596) {
        DAT_2000d598 = DAT_2000d598 + 1 & 1;
        if (DAT_2000d598 == 0) {
          uVar3 = 0;
        }
        else {
          uVar3 = 0x3ff;
        }
        FUN_08010764(5,uVar3);
        if (DAT_2000d598 == 0) {
          uVar3 = 0x3ff;
        }
        else {
          uVar3 = 0;
        }
        FUN_08010764(4,uVar3);
        DAT_2000d596 = 0;
      }
    }
    else if ((DAT_2000d592 == '\x01') && (500 < DAT_2000d596)) {
      DAT_2000d598 = DAT_2000d598 + 1 & 1;
      if (DAT_2000d598 == 0) {
        uVar3 = 0;
      }
      else {
        uVar3 = 0x3ff;
      }
      FUN_08010764(5,uVar3);
      if (DAT_2000d598 == 0) {
        uVar3 = 0;
      }
      else {
        uVar3 = 0x3ff;
      }
      FUN_08010764(4,uVar3);
      DAT_2000d596 = 0;
    }
  }
  return;
}



// ---- FUN_08014c74 @ 08014c74

void FUN_08014c74(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  
  iVar1 = FUN_08014910(&DAT_0801c010,&DAT_20008000,param_3,param_4,param_4);
  if (iVar1 == 0) {
    FUN_08014bac(2);
  }
  else {
    FUN_08014bac(1);
  }
  FUN_080007dc();
  FUN_080106ac();
  do {
    FUN_08014bd4();
    FUN_08000be4();
    FUN_08015bec(3);
  } while( true );
}



// ---- FUN_08014cb0 @ 08014cb0

void FUN_08014cb0(void)

{
  dword dVar1;
  dword dVar2;
  byte bVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined4 uVar10;
  uint uVar11;
  char cVar12;
  char cVar13;
  int iVar14;
  
  FUN_080007dc();
  FUN_08015ba8();
  FUN_080106ac();
  do {
    iVar4 = FUN_08000be4();
  } while (iVar4 == 0);
  FUN_080176c0();
  switch(DAT_2000e3c8) {
  case 1:
    FUN_0801717c();
    iVar6 = 0;
    break;
  case 2:
    FUN_080172ac();
    iVar6 = 0;
    break;
  case 3:
    FUN_080173bc();
    iVar6 = 0;
    break;
  case 4:
    iVar6 = FUN_08017498();
    break;
  default:
    iVar6 = 0;
    break;
  case 8:
    FUN_08017504();
    iVar6 = 0;
  }
  FUN_08013dc4(iVar6 != 0);
  FUN_08015dc4();
  FUN_08010a80();
  dVar1 = TIM10_CNT;
  uVar11 = 0;
  do {
    do {
      if (uVar11 == 0x348) {
        DAT_42410294 = 1;
        DAT_424102a8 = 1;
        bVar3 = FUN_08015a2c(0,0,1);
        FUN_08001414(0,0,(1 << (uint)bVar3) - 1U & 0xffff);
        FUN_080013c8(2,bVar3 - 1,1);
        FUN_08010730(0,0x9c4);
        iVar6 = 0;
        while( true ) {
          FUN_08000be4();
          FUN_08015bec(0);
          FUN_08001518(3);
          iVar5 = FUN_08010744(0);
          if (iVar5 == 0) break;
          iVar5 = FUN_08010744(1);
          if (iVar5 == 0) {
            uVar11 = (uint)(byte)(&DAT_0801ae2d)[iVar6];
            if (uVar11 != 0) {
              iVar6 = iVar6 + 1;
            }
            cVar12 = '$';
            do {
              cVar13 = cVar12 + '\x01';
              FUN_080013c8(0,cVar12,uVar11 & 1);
              uVar11 = uVar11 >> 1;
              cVar12 = cVar13;
            } while (cVar13 != '(');
            iVar5 = 0;
            do {
              iVar14 = iVar5 + 1;
              FUN_08010658(0,iVar5,uVar11 & 1);
              uVar11 = uVar11 >> 1;
              iVar5 = iVar14;
            } while (iVar14 != 3);
            FUN_08010730(1,0x28a);
          }
        }
        FUN_080013c8(2,bVar3 - 1,0);
        FUN_08001414(0,0,0);
        FUN_08010d20();
        FUN_080157a0();
        uVar7 = FUN_08017488(2);
        uVar8 = FUN_08017488(3);
        uVar9 = FUN_08017488(4);
        uVar10 = FUN_08017488(7);
        FUN_08001858(0,uVar7,uVar8,uVar9,0,uVar10);
        FUN_08011b10(0);
        FUN_080121f8();
        FUN_080144d0();
        FUN_08016800();
        uVar7 = FUN_08017488(5);
        uVar8 = FUN_08017488(6);
        FUN_08016978(uVar7,uVar8,1);
        FUN_08015be0();
        FUN_080167f4();
        do {
          dVar1 = TIM10_CNT;
          uVar11 = DAT_2000df00;
          if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
            uVar11 = DAT_2000df00 + 1;
          }
          uVar11 = dVar1 | (uVar11 >> 1) << 0x10;
          iVar6 = iVar4;
          if (uVar11 - DAT_2000d5b8 < 84000) {
            iVar6 = 0;
            uVar11 = DAT_2000d5b8;
          }
          DAT_2000d5b8 = uVar11;
          FUN_08000be4();
          FUN_080107a8();
          FUN_08001518(0);
          FUN_08015bec(1);
          FUN_08011e18();
          if (iVar6 != 0) {
            FUN_08014504(0);
          }
          FUN_08016b78();
          FUN_080116f8();
        } while( true );
      }
      dVar2 = TIM10_CNT;
    } while ((dVar2 - (uVar11 + (dVar1 & 0xffff) & 0xffff) & 0xffff) < 0x54);
    uVar11 = uVar11 + 0x54 & 0xffff;
  } while( true );
}



// ---- FUN_08014f64 @ 08014f64

void FUN_08014f64(int param_1)

{
  short sVar1;
  dword dVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined4 *puVar7;
  
  dVar2 = EXTI_IMR;
  EXTI_IMR = dVar2 & ~(uint)*(ushort *)(&DAT_0801ae34 + param_1 * 2);
  EXTI_PR = (uint)*(ushort *)(&DAT_0801ae34 + param_1 * 2);
  puVar7 = (undefined4 *)(&DAT_2000e4d0)[param_1];
  iVar6 = (&DAT_2000d5c0)[param_1];
  iVar3 = 0;
  iVar4 = 0;
  do {
    sVar1 = *(short *)(iVar6 + 2);
    iVar5 = iVar4;
    if (sVar1 != 0) {
      iVar5 = iVar4 + 1;
      *(short *)(puVar7 + iVar4 * 4 + 4) = (short)iVar3;
      *(short *)((int)puVar7 + iVar4 * 0x10 + 0x12) = sVar1;
      puVar7[iVar4 * 4 + 5] = *(undefined4 *)(iVar6 + 4);
      puVar7[iVar4 * 4 + 6] = *(undefined4 *)(iVar6 + 8);
      puVar7[iVar4 * 4 + 7] = *(undefined4 *)(iVar6 + 0xc);
    }
    iVar3 = iVar3 + 1;
    iVar6 = iVar6 + 0x10;
    iVar4 = iVar5;
  } while (iVar3 != 0x3f0);
  *puVar7 = 0x44454854;
  puVar7[1] = iVar5;
  return;
}



// ---- FUN_08014fcc @ 08014fcc

void FUN_08014fcc(int param_1,int param_2)

{
  dword dVar1;
  int iVar2;
  undefined2 uVar3;
  uint uVar4;
  
  FUN_08010780(param_1,(&DAT_2000d5cc)[param_1 * 8],(&DAT_2000d5d2)[param_1 * 8]);
  iVar2 = param_1 * 0x11c + DAT_2000d5bc;
  *(undefined2 *)(iVar2 + 0x112) = 0x210;
  *(undefined4 *)(iVar2 + 0x100) = 0;
  *(undefined1 *)(iVar2 + 0x110) = 0;
  if (param_2 == 0) {
    uVar3 = 0x14;
  }
  else {
    uVar3 = 1000;
  }
  *(undefined2 *)(iVar2 + 0x10c) = uVar3;
  dVar1 = TIM10_CNT;
  uVar4 = DAT_2000df00;
  if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
    uVar4 = DAT_2000df00 + 1;
  }
  uVar4 = dVar1 | (uVar4 >> 1) << 0x10;
  *(uint *)(iVar2 + 0x104) = uVar4;
  *(uint *)(iVar2 + 0x108) = uVar4;
  *(undefined2 *)(iVar2 + 0x116) = 0x100;
  return;
}



// ---- FUN_08015044 @ 08015044

void FUN_08015044(uint param_1)

{
  dword dVar1;
  
  FUN_080004e8((&DAT_2000d5c0)[param_1],0x4000);
  FUN_08010780(param_1 ^ 1,0);
  EXTI_PR = (uint)*(ushort *)(&DAT_0801ae34 + param_1 * 2);
  dVar1 = EXTI_IMR;
  EXTI_IMR = *(ushort *)(&DAT_0801ae34 + param_1 * 2) | dVar1;
  FUN_08014fcc(param_1,1);
  return;
}



// ---- FUN_0801508c @ 0801508c

void FUN_0801508c(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  FUN_08001414(0,0,(1 << (param_1 & 0xff)) - 1U & 0xffff);
  FUN_08001414(2,0);
  if (param_1 == 0x10) {
    return;
  }
  FUN_080013c8(2,param_1 & 0xff,1,param_4);
  return;
}



// ---- EXTI0_IRQHandler @ 080150c0

void EXTI0_IRQHandler(void)

{
  char cVar1;
  byte bVar2;
  dword dVar3;
  int iVar4;
  uint uVar5;
  int iVar6;
  
  iVar4 = DAT_2000d5bc;
  dVar3 = TIM10_CNT;
  uVar5 = DAT_2000df00;
  if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar3 < 0x4000)) {
    uVar5 = DAT_2000df00 + 1;
  }
  EXTI_PR = 1;
  uVar5 = dVar3 | (uVar5 >> 1) << 0x10;
  if ((*(char *)(DAT_2000d5bc + 0x117) == '\x01') && (*(short *)(DAT_2000d5bc + 0x10c) == 0)) {
    if (*(char *)(DAT_2000d5bc + 0x115) == '\0') {
      cVar1 = *(char *)(DAT_2000d5bc + 0x114);
      if ((cVar1 != '\0') && (*(char *)(DAT_2000d5bc + 0x110) != '\0')) {
        bVar2 = *(byte *)(DAT_2000d5bc + 0x116);
        iVar6 = *(int *)(DAT_2000d5bc + 0x100);
        *(char *)(DAT_2000d5bc + 0x114) = cVar1 + -1;
        *(byte *)(iVar4 + 0x116) = bVar2 + 1;
        *(uint *)(iVar4 + (bVar2 + 0x20) * 4) = uVar5 - iVar6;
        if (cVar1 == '\x01') {
          *(undefined1 *)(iVar4 + 0x117) = 3;
        }
      }
    }
    else {
      *(char *)(DAT_2000d5bc + 0x115) = *(char *)(DAT_2000d5bc + 0x115) + -1;
    }
    *(undefined1 *)(iVar4 + 0x110) = 1;
    *(uint *)(iVar4 + 0x100) = uVar5;
    *(undefined2 *)(iVar4 + 0x10e) = 20000;
  }
  return;
}



// ---- EXTI4_IRQHandler @ 080150f0

void EXTI4_IRQHandler(void)

{
  char cVar1;
  byte bVar2;
  dword dVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  int iVar7;
  
  iVar4 = DAT_2000d5bc;
  dVar3 = TIM10_CNT;
  uVar6 = DAT_2000df00;
  if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar3 < 0x4000)) {
    uVar6 = DAT_2000df00 + 1;
  }
  EXTI_PR = 0x10;
  uVar6 = dVar3 | (uVar6 >> 1) << 0x10;
  iVar5 = DAT_2000d5bc + 0x11c;
  if ((*(char *)(DAT_2000d5bc + 0x233) == '\x01') && (*(short *)(DAT_2000d5bc + 0x228) == 0)) {
    if (*(char *)(DAT_2000d5bc + 0x231) == '\0') {
      cVar1 = *(char *)(DAT_2000d5bc + 0x230);
      if ((cVar1 != '\0') && (*(char *)(DAT_2000d5bc + 0x22c) != '\0')) {
        bVar2 = *(byte *)(DAT_2000d5bc + 0x232);
        iVar7 = *(int *)(DAT_2000d5bc + 0x21c);
        *(char *)(DAT_2000d5bc + 0x230) = cVar1 + -1;
        *(byte *)(iVar4 + 0x232) = bVar2 + 1;
        *(uint *)(iVar5 + (bVar2 + 0x20) * 4) = uVar6 - iVar7;
        if (cVar1 == '\x01') {
          *(undefined1 *)(iVar4 + 0x233) = 3;
        }
      }
    }
    else {
      *(char *)(DAT_2000d5bc + 0x231) = *(char *)(DAT_2000d5bc + 0x231) + -1;
    }
    *(undefined1 *)(iVar4 + 0x22c) = 1;
    *(uint *)(iVar4 + 0x21c) = uVar6;
    *(undefined2 *)(iVar4 + 0x22a) = 20000;
  }
  return;
}



// ---- FUN_08015120 @ 08015120

void FUN_08015120(void)

{
  short sVar1;
  int iVar2;
  int iVar3;
  
  iVar2 = DAT_2000d5bc + 0x238;
  iVar3 = DAT_2000d5bc;
  do {
    if (*(char *)(iVar3 + 0x117) == '\x01') {
      sVar1 = *(short *)(iVar3 + 0x10c);
      if (sVar1 == 0) {
        if (*(short *)(iVar3 + 0x10e) != 0) {
          *(short *)(iVar3 + 0x10e) = *(short *)(iVar3 + 0x10e) + -1;
        }
      }
      else {
        *(short *)(iVar3 + 0x10c) = sVar1 + -1;
        if (sVar1 == 1) {
          *(undefined1 *)(iVar3 + 0x115) = 2;
          *(char *)(iVar3 + 0x114) = *(char *)(iVar3 + 0x112) - *(char *)(iVar3 + 0x116);
          *(undefined2 *)(iVar3 + 0x10e) = 20000;
        }
      }
    }
    iVar3 = iVar3 + 0x11c;
  } while (iVar3 != iVar2);
  return;
}



// ---- FUN_0801517c @ 0801517c

int FUN_0801517c(uint param_1,uint param_2)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  
  iVar5 = 0;
  if (param_1 != 0) {
    uVar3 = param_2 * 0x2e05d1;
    if (uVar3 < param_1) {
      iVar5 = 0x1500;
      do {
        param_1 = param_1 >> 1;
        iVar5 = iVar5 + -0xc00;
      } while (uVar3 < param_1);
    }
    else {
      iVar5 = 0x1500;
      for (; param_1 <= uVar3 >> 1; param_1 = param_1 << 1) {
        iVar5 = iVar5 + 0xc00;
      }
    }
    param_2 = (param_1 + (param_2 >> 1)) / param_2;
    uVar3 = 0;
    uVar2 = 0xc;
    while (uVar4 = uVar2, uVar2 = uVar3 + uVar4 >> 1, uVar3 != uVar2) {
      if (param_2 <= *(uint *)(&UNK_0801ae38 + uVar2 * 4)) {
        uVar3 = uVar2;
        uVar2 = uVar4;
      }
    }
    uVar1 = FUN_08010430(param_2,*(undefined4 *)(&UNK_0801ae68 + uVar3 * 4),0x1e);
    uVar2 = 0;
    uVar4 = 0x100;
    while (uVar6 = uVar4, uVar4 = uVar2 + uVar6 >> 1, uVar2 != uVar4) {
      if (uVar1 <= *(uint *)(&UNK_0801ae98 + uVar4 * 4)) {
        uVar2 = uVar4;
        uVar4 = uVar6;
      }
    }
    iVar5 = iVar5 + uVar3 * 0x100 + uVar2;
  }
  return iVar5;
}



// ---- FUN_0801520c @ 0801520c

void FUN_0801520c(int param_1)

{
  byte bVar1;
  int iVar2;
  uint uVar3;
  
  bVar1 = (&DAT_2000d5ca)[param_1 * 0x10];
  uVar3 = (uint)(ushort)(&DAT_2000d5cc)[param_1 * 8];
  if (bVar1 == 0) {
    (&DAT_2000d5d4)[param_1 * 8] = 0x40;
  }
  else {
    (&DAT_2000d5d4)[param_1 * 8] = (&DAT_2000d5d2)[param_1 * 8];
  }
  if ((*(ushort *)(&DAT_2000d5ce + param_1 * 0x10) == uVar3) ||
     (iVar2 = (&DAT_2000d5c0)[param_1] + uVar3 * 0x10,
     uVar3 + 1 < (uint)*(ushort *)((&DAT_2000d5c0)[param_1] + uVar3 * 0x10))) {
    (&DAT_2000d5d2)[param_1 * 8] = 0x3c0;
  }
  else {
    iVar2 = (int)(((uint)bVar1 * 0x380 + 0x380) * 0x100) /
            (int)(((uint)*(ushort *)(iVar2 + 0x12) - (uint)*(ushort *)(iVar2 + 2)) * 7) + 0x40;
    if (0x3bf < iVar2) {
      iVar2 = 0x3c0;
    }
    (&DAT_2000d5d2)[param_1 * 8] = (short)iVar2;
  }
  return;
}



// ---- FUN_0801527c @ 0801527c

void FUN_0801527c(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  byte bVar2;
  undefined2 uVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint *puVar7;
  int iVar8;
  uint uVar9;
  int iVar10;
  uint uVar11;
  int iVar12;
  uint uVar13;
  uint *puVar14;
  uint uVar15;
  uint uVar16;
  
  uVar6 = param_1 * 0x11c + DAT_2000d5bc;
  uVar5 = (uint)*(byte *)(uVar6 + 0x112);
  uVar15 = (uint)*(byte *)(uVar6 + 0x113);
  iVar12 = uVar5 + uVar15 * -2;
  puVar7 = (uint *)(uVar6 + 0x80);
  for (uVar11 = 0; uVar11 < uVar15; uVar11 = uVar11 + 1) {
    uVar4 = 0;
    uVar13 = 0;
    puVar14 = puVar7;
    for (uVar9 = 0; uVar9 < uVar5; uVar9 = uVar9 + 1) {
      uVar16 = *puVar14;
      if ((uVar16 != 0) && (uVar13 < uVar16)) {
        uVar4 = uVar9;
        uVar13 = uVar16;
      }
      puVar14 = puVar14 + 1;
    }
    *(undefined4 *)(uVar6 + (uVar4 + 0x20) * 4) = 0;
  }
  for (uVar11 = 0; uVar11 < uVar15; uVar11 = uVar11 + 1) {
    uVar4 = 0;
    uVar13 = 0xffffffff;
    puVar14 = puVar7;
    for (uVar9 = 0; uVar9 < uVar5; uVar9 = uVar9 + 1) {
      uVar16 = *puVar14;
      if ((uVar16 != 0) && (uVar16 < uVar13)) {
        uVar4 = uVar9;
        uVar13 = uVar16;
      }
      puVar14 = puVar14 + 1;
    }
    *(undefined4 *)(uVar6 + (uVar4 + 0x20) * 4) = 0;
  }
  puVar14 = puVar7 + uVar5;
  uVar5 = 0;
  for (; puVar7 != puVar14; puVar7 = puVar7 + 1) {
    uVar6 = *puVar7;
    uVar5 = uVar5 + uVar6;
  }
  iVar1 = param_1 * 0x10;
  uVar3 = FUN_0801517c(uVar5,iVar12,uVar6,puVar7,param_4);
  bVar2 = (&DAT_2000d5c9)[iVar1];
  if (bVar2 < 2) {
    uVar11 = (uint)(ushort)(&DAT_2000d5cc)[param_1 * 8];
    uVar6 = iVar12 * 0x4f1a000;
    uVar15 = uVar6 / uVar5;
    uVar6 = (uVar6 - uVar5 * uVar15) * 0x100;
    uVar4 = uVar6 / uVar5;
    iVar12 = (&DAT_2000d5c0)[param_1];
    iVar10 = iVar12 + uVar11 * 0x10;
    iVar8 = ((uVar6 - uVar5 * uVar4) * 0x100) / uVar5 + (uVar4 + uVar15 * 0x100) * 0x100;
    if ((&DAT_2000d5ca)[iVar1] == '\0') {
      *(undefined2 *)(iVar10 + 2) = uVar3;
      *(int *)(iVar10 + 4) = iVar8;
      if (bVar2 == 0) {
        uVar5 = (uint)*(ushort *)(&DAT_2000d5ce + iVar1);
        if (uVar5 < uVar11) {
          *(uint *)(iVar10 + 0xc) =
               (uint)(iVar8 - *(int *)(iVar12 + uVar5 * 0x10 + 4)) / (uVar11 - uVar5);
        }
      }
      else {
        uVar5 = (uint)*(ushort *)(&DAT_2000d5d0 + iVar1);
        if (uVar11 < uVar5) {
          iVar12 = iVar12 + uVar5 * 0x10;
          *(uint *)(iVar12 + 0xc) = (uint)(*(int *)(iVar12 + 4) - iVar8) / (uVar5 - uVar11);
        }
      }
    }
    else {
      *(int *)(iVar10 + 8) = iVar8;
    }
  }
  return;
}



// ---- FUN_080153b0 @ 080153b0

undefined1 FUN_080153b0(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  ushort uVar1;
  undefined2 uVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  undefined1 uVar6;
  int iVar7;
  
  iVar5 = param_1 * 0x11c + DAT_2000d5bc;
  if (*(char *)(iVar5 + 0x117) == '\x03') {
    *(undefined1 *)(iVar5 + 0x117) = 0;
    FUN_0801527c();
    iVar7 = param_1 * 0x10;
    iVar5 = 1;
    if ((&DAT_2000d5ca)[iVar7] == '\0') {
      (&DAT_2000d5ca)[iVar7] = 1;
      (&DAT_2000d5d2)[param_1 * 8] = 0x3c0;
      FUN_08014fcc(param_1,0,&DAT_2000d5bc + param_1 * 4,0x3c0,param_4);
      return 0;
    }
    (&DAT_2000d5ca)[iVar7] = 0;
    (&DAT_2000d5d2)[param_1 * 8] = 0x40;
  }
  else {
    if ((*(char *)(iVar5 + 0x117) != '\x01') || (*(int *)(iVar5 + 0x10c) != 0)) {
      return 0;
    }
    *(undefined1 *)(iVar5 + 0x117) = 0;
    DAT_2000e4cc = DAT_2000e4cc + 1;
    iVar5 = 2;
  }
  iVar7 = param_1 * 0x10;
  if ((&DAT_2000d5c9)[iVar7] == '\0') {
    if (iVar5 == 1) {
      uVar4 = (uint)(ushort)(&DAT_2000d5cc)[param_1 * 8];
      *(undefined2 *)(&DAT_2000d5ce + iVar7) = (&DAT_2000d5cc)[param_1 * 8];
      iVar5 = 1;
      if (0xf < uVar4) {
        iVar5 = 2;
        for (iVar3 = (int)uVar4 >> 4; iVar3 != 1; iVar3 = iVar3 >> 1) {
          iVar5 = iVar5 << 1;
        }
      }
      uVar2 = (undefined2)(iVar5 + uVar4);
      (&DAT_2000d5cc)[param_1 * 8] = uVar2;
      if ((iVar5 + uVar4 & 0xffff) < 0x3f0) {
        *(undefined2 *)((&DAT_2000d5c0)[param_1] + uVar4 * 0x10) = uVar2;
LAB_08015454:
        uVar6 = 0;
        goto LAB_08015470;
      }
    }
    *(undefined2 *)(&DAT_2000d5d0 + iVar7) = 0x100;
    uVar6 = 1;
    (&DAT_2000d5cc)[param_1 * 8] = 0xf0;
    (&DAT_2000d5c9)[iVar7] = 1;
  }
  else if ((&DAT_2000d5c9)[iVar7] == '\x01') {
    if (iVar5 == 1) {
      uVar1 = (&DAT_2000d5cc)[param_1 * 8];
      uVar4 = (uint)uVar1;
      if (0xbff < *(ushort *)((&DAT_2000d5c0)[param_1] + uVar4 * 0x10 + 2)) {
        *(undefined2 *)((&DAT_2000d5c0)[param_1] + uVar4 * 0x10) =
             *(undefined2 *)(&DAT_2000d5d0 + iVar7);
        *(ushort *)(&DAT_2000d5d0 + iVar7) = uVar1;
        iVar5 = 1;
        if (0xf < (int)(uVar4 - 1)) {
          iVar5 = 2;
          for (iVar3 = (int)(uVar4 - 1) >> 4; iVar3 != 1; iVar3 = iVar3 >> 1) {
            iVar5 = iVar5 << 1;
          }
        }
        (&DAT_2000d5cc)[param_1 * 8] = (short)(uVar4 - iVar5);
        if (1 < (uVar4 - iVar5 & 0xffff)) goto LAB_08015454;
      }
    }
    (&DAT_2000d5c9)[iVar7] = 3;
    uVar6 = 0;
    (&DAT_2000d5cc)[param_1 * 8] = *(undefined2 *)(&DAT_2000d5d0 + iVar7);
    *(undefined2 *)(&DAT_2000d5ca + iVar7) = 0;
    FUN_0801520c(param_1);
  }
  else {
    uVar6 = 0;
  }
  if ((&DAT_2000d5c9)[iVar7] == '\x03') {
    return uVar6;
  }
LAB_08015470:
  FUN_08014fcc(param_1,uVar6);
  return uVar6;
}



// ---- FUN_080154e4 @ 080154e4

void FUN_080154e4(void)

{
  dword dVar1;
  int iVar2;
  uint uVar3;
  undefined4 in_r3;
  
  dVar1 = EXTI_EMR;
  EXTI_EMR = dVar1 | 0x11;
  dVar1 = EXTI_RTSR;
  EXTI_RTSR = dVar1 | 0x11;
  dVar1 = SYSCFG_EXTICR1;
  SYSCFG_EXTICR1 = dVar1;
  dVar1 = SYSCFG_EXTICR2;
  SYSCFG_EXTICR2 = dVar1 | 2;
  NVIC_IPR1._2_1_ = 0;
  NVIC_IPR2._2_1_ = 0;
  NVIC_ISER0 = 0x40;
  NVIC_ISER0 = 0x400;
  FUN_08010764(4,0,0x400,&NVIC_ISER0,in_r3);
  FUN_08010764(5,0);
  iVar2 = FUN_08001974(0);
  DAT_2000d5bc = iVar2 + 0x200;
  DAT_2000e4d0 = iVar2 + 0x800;
  DAT_2000e4d4 = iVar2 + 0xe00;
  DAT_2000d5c0 = &DAT_20004000;
  DAT_2000d5c4 = &DAT_20004000;
  FUN_080013c8(0,0x27,1);
  FUN_080013c8(0,0x24,1);
  dVar1 = TIM10_CNT;
  uVar3 = DAT_2000df00;
  if (((DAT_2000df00 & 1) != 0) && (dVar1 < 0x4000)) {
    uVar3 = DAT_2000df00 + 1;
  }
  DAT_2000d5e8 = dVar1 | (uVar3 >> 1) << 0x10;
  DAT_2000d5c9 = 0;
  DAT_2000d5d9 = 0;
  DAT_2000d5cc = 0x100;
  DAT_2000d5d2 = 0x40;
  DAT_2000d5d4 = 0;
  DAT_2000d5d6 = 0;
  DAT_2000d5dc = 0x100;
  DAT_2000d5e2 = 0x40;
  DAT_2000d5e4 = 0;
  DAT_2000d5e6 = 0;
  return;
}



// ---- FUN_080155c0 @ 080155c0

void FUN_080155c0(void)

{
  if (DAT_2000d5ec == '\x01') {
    return;
  }
  DAT_2000d5ec = 1;
  FUN_080154e4();
  DAT_2000d5ed = 0;
  FUN_08015044();
  return;
}



// ---- FUN_080155e8 @ 080155e8

void FUN_080155e8(void)

{
  dword dVar1;
  uint uVar2;
  
  if (DAT_2000d5ec == '\x01') {
    dVar1 = TIM10_CNT;
    uVar2 = DAT_2000df00;
    if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
      uVar2 = DAT_2000df00 + 1;
    }
    uVar2 = dVar1 | (uVar2 >> 1) << 0x10;
    if (41999 < uVar2 - DAT_2000d5e8) {
      DAT_2000d5e8 = uVar2;
      FUN_08015120();
    }
    FUN_080153b0(DAT_2000d5ed);
    uVar2 = (uint)DAT_2000d5ed;
    if ((&DAT_2000d5c9)[uVar2 * 0x10] == '\x03') {
      FUN_08014f64(uVar2);
      DAT_2000d5ed = (byte)(uVar2 + 1);
      if ((uVar2 + 1 & 0xff) < 2) {
        FUN_08015044();
        return;
      }
      DAT_2000d5ec = '\x02';
    }
  }
  return;
}



// ---- FUN_08015664 @ 08015664

undefined1 FUN_08015664(void)

{
  return DAT_2000d5ec;
}



// ---- FUN_08015670 @ 08015670

void FUN_08015670(void)

{
  FUN_080176c0();
  FUN_080178c0(0x20000000);
  FUN_0801797c(0,DAT_2000e4d0);
  FUN_0801797c(1,DAT_2000e4d4);
  FUN_08000288();
  FUN_08001974(0);
  FUN_0801799c();
  FUN_08000294();
  return;
}



// ---- FUN_080156ac @ 080156ac

void FUN_080156ac(void)

{
  dword dVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  
  FUN_080154e4();
  FUN_080013c8(0,0x27,1);
  iVar6 = 0x2000d5c8;
  FUN_080013c8(0,0x24,1);
  iVar5 = 0;
  iVar7 = 4;
  iVar4 = 0;
  while( true ) {
    FUN_0801508c(iVar4 << 3);
    FUN_08015044(iVar4);
    do {
      FUN_08001518(3);
      dVar1 = TIM10_CNT;
      uVar3 = DAT_2000df00;
      if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
        uVar3 = DAT_2000df00 + 1;
      }
      uVar3 = dVar1 | (uVar3 >> 1) << 0x10;
      if (41999 < uVar3 - DAT_2000d5e8) {
        iVar5 = iVar5 + 1;
        DAT_2000d5e8 = uVar3;
        FUN_08015120();
        if (iVar5 == 8) {
          FUN_08001340();
          iVar5 = 0;
        }
      }
      iVar2 = FUN_080153b0(iVar4);
      if (iVar2 != 0) {
        FUN_0801508c(iVar7);
      }
    } while (*(char *)(iVar6 + 1) != '\x03');
    FUN_08014f64(iVar4);
    iVar6 = iVar6 + 0x10;
    iVar7 = iVar7 + 8;
    if (iVar4 != 0) break;
    iVar4 = 1;
  }
  FUN_0801508c(0x10);
  FUN_08015670();
  FUN_080013c8(0,0x25,iVar4);
  FUN_080013c8(0,0x26,iVar4);
  FUN_080007dc();
  FUN_080106ac();
  while (iVar4 = FUN_08000be4(), iVar4 == 0) {
    FUN_08001518(3);
  }
  do {
    FUN_08001518(3);
    FUN_08015bec(0);
    FUN_08000be4();
  } while( true );
}



// ---- FUN_080157a0 @ 080157a0

void FUN_080157a0(void)

{
  int iVar1;
  ushort uVar2;
  ushort uVar3;
  uint uVar4;
  char *pcVar5;
  uint uVar6;
  int iVar7;
  char *pcVar8;
  
  DAT_2000e4d0 = FUN_080177e8(0);
  DAT_2000e4d4 = FUN_080177e8(1);
  iVar1 = 0;
  do {
    pcVar5 = (char *)(&DAT_2000e4d0)[iVar1];
    if (*pcVar5 == 'T') {
      uVar4 = 0;
      pcVar8 = pcVar5 + 0x10;
      uVar2 = 0;
      do {
        uVar3 = uVar2;
        if ((uint)*(ushort *)(pcVar5 + 0x12) <= (uVar4 & 0xff) * 0x100) break;
        uVar4 = uVar4 + 1;
        uVar3 = uVar2 + 0x100;
        uVar2 = uVar2 + 0x100;
      } while (uVar4 != 0x80);
      iVar7 = *(int *)(pcVar5 + 4);
      uVar6 = 0;
      do {
        for (; (uVar6 < iVar7 - 1U && (*(ushort *)(pcVar8 + 0x12) <= uVar3)); pcVar8 = pcVar8 + 0x10
            ) {
          uVar6 = uVar6 + 1;
        }
        *(char *)(iVar1 * 0x80 + 0x2000e3cc + uVar4) = (char)uVar6;
        uVar4 = uVar4 + 1;
        uVar3 = uVar3 + 0x100;
      } while (uVar4 != 0x80);
    }
    else {
      (&DAT_2000e4d0)[iVar1] = 0;
    }
    if (iVar1 != 0) {
      return;
    }
    iVar1 = 1;
  } while( true );
}



// ---- FUN_08015838 @ 08015838

void FUN_08015838(int param_1,uint param_2)

{
  int iVar1;
  ushort uVar2;
  short sVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  int iVar8;
  uint uVar9;
  uint uVar10;
  int iVar11;
  
  iVar7 = (&DAT_2000e4d0)[param_1];
  if ((param_2 & 0x8000) != 0) {
    param_2 = 0x7fff;
  }
  if (iVar7 != 0) {
    uVar10 = param_2 >> 8;
    uVar5 = (uint)*(byte *)(param_1 * 0x80 + 0x2000e3cc + uVar10);
    iVar8 = iVar7 + uVar5 * 0x10;
    if (*(ushort *)(iVar8 + 0x12) <= param_2) {
      iVar1 = FUN_08010430(*(undefined4 *)(&UNK_0801b298 + (param_2 & 0xff) * 4),
                           *(undefined4 *)(&UNK_0801ae68 + (uVar10 % 0xc) * 4),0x1e);
      uVar2 = *(ushort *)(iVar8 + 0x10);
      iVar11 = *(int *)(iVar8 + 0x14);
      uVar9 = *(uint *)(iVar8 + 0x18);
      uVar10 = iVar1 >> ((0x83 - uVar10) / 0xc & 0xff);
      if ((uVar5 < *(int *)((&DAT_2000e4d0)[param_1] + 4) - 1U) && (uVar9 < uVar10)) {
        iVar7 = iVar7 + (uVar5 + 1) * 0x10;
        uVar5 = (uint)*(ushort *)(iVar7 + 0x10) - (uint)uVar2;
        if (1 < uVar5) {
          uVar4 = *(int *)(iVar7 + 0x14) - iVar11;
          uVar6 = (uVar5 * (uVar10 - iVar11)) / uVar4;
          iVar11 = iVar11 + (uVar6 * uVar4) / uVar5;
          uVar9 = uVar9 + (uVar6 * (*(int *)(iVar7 + 0x18) - uVar9)) / uVar5;
          uVar2 = uVar2 + (short)uVar6;
        }
      }
      iVar7 = (int)((uVar10 - iVar11) * 0x380) / (int)(uVar9 - iVar11) + 0x40;
      if (iVar7 < 0x400) {
        sVar3 = (short)DAT_2000e4d8 + (short)iVar7;
      }
      else {
        sVar3 = (short)DAT_2000e4d8 + 0x3ff;
      }
      FUN_08010780(param_1,uVar2,sVar3);
      return;
    }
  }
  return;
}



// ---- FUN_08015930 @ 08015930

void FUN_08015930(void)

{
  dword dVar1;
  dword dVar2;
  uint uVar3;
  
  uVar3 = 0;
  DAT_424102a8 = 0;
  dVar1 = TIM10_CNT;
  do {
    do {
      if (uVar3 == 0x348) {
        FUN_08010b20();
        dVar1 = TIM10_CNT;
        uVar3 = 0;
        do {
          do {
            if (uVar3 == 0x348) {
              return;
            }
            dVar2 = TIM10_CNT;
          } while ((dVar2 - ((dVar1 & 0xffff) + uVar3 & 0xffff) & 0xffff) < 0x54);
          uVar3 = uVar3 + 0x54 & 0xffff;
        } while( true );
      }
      dVar2 = TIM10_CNT;
    } while ((dVar2 - (uVar3 + (dVar1 & 0xffff) & 0xffff) & 0xffff) < 0x54);
    uVar3 = uVar3 + 0x54 & 0xffff;
  } while( true );
}



// ---- FUN_0801598a @ 0801598a

void FUN_0801598a(void)

{
  int iVar1;
  int iVar2;
  
  iVar2 = 0;
  do {
    FUN_08010658(0,iVar2);
    FUN_08010658(1,iVar2,0);
    FUN_08010658(2,iVar2,0);
    iVar1 = iVar2 + 1;
    FUN_0801068c(iVar2,0);
    iVar2 = iVar1;
  } while (iVar1 != 3);
  iVar2 = 0;
  do {
    iVar1 = iVar2 + 1;
    FUN_08010764(iVar2,0);
    iVar2 = iVar1;
  } while (iVar1 != 0xf);
  DAT_424002bc = 0;
  return;
}



// ---- FUN_080159d8 @ 080159d8

uint FUN_080159d8(void)

{
  short sVar1;
  uint uVar2;
  uint uVar3;
  
  sVar1 = FUN_08017488(1);
  uVar2 = FUN_08000c4c(3);
  uVar3 = 0;
  do {
    if (uVar2 < (ushort)(&DAT_0801b698)[sVar1 * 0x10 + uVar3]) {
      return uVar3 & 0xff;
    }
    uVar3 = uVar3 + 1;
  } while (uVar3 != 0x10);
  return 0x10;
}



// ---- FUN_08015a0c @ 08015a0c

uint FUN_08015a0c(uint param_1)

{
  uint uVar1;
  
  uVar1 = 0;
  do {
    if (param_1 < (ushort)(&DAT_0801b698)[uVar1]) {
      return uVar1 & 0xff;
    }
    uVar1 = uVar1 + 1;
  } while (uVar1 != 0x10);
  return 0x10;
}



// ---- FUN_08015a2c @ 08015a2c

void FUN_08015a2c(int param_1,int param_2,uint param_3)

{
  uint uVar1;
  int iVar2;
  byte bVar3;
  byte bVar4;
  
  uVar1 = FUN_080159d8();
  if (param_3 <= uVar1) {
    if (DAT_2000d5f0 != '\0') {
      if (uVar1 == param_3) {
        if (DAT_2000d5f1 == '\0') {
          DAT_2000d5f1 = '\x01';
          DAT_2000d5f2 = 1;
          DAT_2000d5f4 = 100;
        }
      }
      else if ((uVar1 == 0x10) && (DAT_2000d5f1 != '\0')) {
        DAT_2000d5f1 = '\0';
      }
    }
    return;
  }
  if (param_2 != 0) {
    FUN_08015930();
  }
  FUN_080170c4();
  if (param_1 == 1) {
    if (param_2 == 0) {
      FUN_08015930();
    }
    FUN_0801e030();
  }
  FUN_0801598a();
  FUN_08010730(0,1);
  FUN_08010b5c();
  bVar4 = 0;
  do {
    while (iVar2 = FUN_08010744(0), iVar2 != 0) {
      FUN_08001518(3);
    }
    bVar3 = bVar4 & 1;
    bVar4 = bVar4 + 1;
    FUN_080013c8(0,0,bVar3 == 0);
    FUN_08010730(0,0x7d);
  } while (bVar4 != 0x10);
  do {
    FUN_08001518(3);
    DAT_42400290 = 0;
  } while( true );
}



// ---- FUN_08015b94 @ 08015b94

void FUN_08015b94(void)

{
  DAT_2000d5f8 = 1;
  DAT_2000d5f9 = DAT_2000d5f9 + '\x01';
  return;
}



// ---- FUN_08015ba8 @ 08015ba8

void FUN_08015ba8(void)

{
  DAT_2000d5fc = 14400000;
  return;
}



// ---- FUN_08015be0 @ 08015be0

void FUN_08015be0(void)

{
  DAT_2000d5f0 = 1;
  return;
}



// ---- FUN_08015bec @ 08015bec

/* WARNING: Removing unreachable block (ram,0x08015b34) */

void FUN_08015bec(int param_1)

{
  int iVar1;
  uint uVar2;
  byte bVar3;
  byte bVar4;
  
  iVar1 = FUN_08000c64(2);
  if (DAT_2000d601 == 3) {
LAB_08015c22:
    if ((iVar1 == 0) || ((int)((uint)DAT_2000d600 << 0x1c) < 0)) {
      DAT_2000d604 = 0;
      goto LAB_08015c74;
    }
    if (DAT_2000d604 == 0) {
      DAT_2000d604 = 400;
    }
    if (DAT_2000d5f8 == '\0') goto LAB_08015cce;
    DAT_2000d604 = DAT_2000d604 + -1;
    if (DAT_2000d604 == 0) {
      FUN_0801598a();
      if (param_1 != 3) {
        FUN_08010b5c();
      }
      FUN_08015930();
      FUN_080170c4();
      if (param_1 == 1) {
        FUN_0801e030();
      }
      do {
        if (param_1 != 3) {
          FUN_08001518(3);
        }
        DAT_42400290 = 0;
      } while( true );
    }
  }
  else {
    uVar2 = FUN_08010758();
    if (499 < uVar2) {
      DAT_2000d601 = DAT_2000d601 | 1;
    }
    if (iVar1 == 0) {
      DAT_2000d601 = DAT_2000d601 | 2;
    }
    if (DAT_2000d601 == 3) goto LAB_08015c22;
LAB_08015c74:
    if (DAT_2000d5f8 == '\0') goto LAB_08015cce;
  }
  DAT_2000d5f8 = '\0';
  if ((DAT_2000d5f1 != '\0') && (DAT_2000d5f4 = DAT_2000d5f4 + -1, DAT_2000d5f4 == 0)) {
    if (DAT_2000d5f2 == '\0') {
      DAT_2000d5f2 = '\x01';
      DAT_2000d5f4 = 100;
    }
    else {
      DAT_2000d5f2 = '\0';
      DAT_2000d5f4 = 0xf3c;
    }
  }
  iVar1 = FUN_08017488(0);
  if (((iVar1 != 0) && (DAT_2000d600 == 0)) && (DAT_2000d5fc = DAT_2000d5fc + -1, DAT_2000d5fc == 0)
     ) {
    FUN_08015930();
    FUN_080170c4();
    if (param_1 == 1) {
      FUN_0801e030();
    }
    do {
      DAT_42400290 = 0;
    } while( true );
  }
LAB_08015cce:
  if ((param_1 == 3) || (DAT_2000d5f9 < 4)) {
    return;
  }
  DAT_2000d5f9 = 0;
  iVar1 = FUN_080159d8();
  if (iVar1 == 0) {
    DAT_2000d5f6 = DAT_2000d5f6 + 1;
    if (500 < DAT_2000d5f6) {
      FUN_08015930();
      FUN_080170c4();
      if (param_1 == 1) {
        FUN_0801e030();
      }
      FUN_0801598a();
      FUN_08010730(0,1);
      FUN_08010b5c();
      bVar4 = 0;
      do {
        while (iVar1 = FUN_08010744(0), iVar1 != 0) {
          FUN_08001518(3);
        }
        bVar3 = bVar4 & 1;
        bVar4 = bVar4 + 1;
        FUN_080013c8(0,0,bVar3 == 0);
        FUN_08010730(0,0x7d);
      } while (bVar4 != 0x10);
      do {
        FUN_08001518(3);
        DAT_42400290 = 0;
      } while( true );
    }
  }
  else {
    if (DAT_2000d5f0 != '\0') {
      if (iVar1 == 1) {
        if (DAT_2000d5f1 == '\0') {
          DAT_2000d5f1 = '\x01';
          DAT_2000d5f2 = '\x01';
          DAT_2000d5f4 = 100;
        }
      }
      else if ((iVar1 == 0x10) && (DAT_2000d5f1 != '\0')) {
        DAT_2000d5f1 = '\0';
      }
    }
    DAT_2000d5f6 = 0;
  }
  return;
}



// ---- FUN_08015cf4 @ 08015cf4

float FUN_08015cf4(float param_1)

{
  if (param_1 < 1.0) {
    if (param_1 <= -1.0) {
      param_1 = -1.0;
    }
    return param_1;
  }
  return 1.0;
}



// ---- FUN_08015d1c @ 08015d1c

float FUN_08015d1c(float param_1,float param_2,float param_3)

{
  if (param_1 < param_3) {
    if (param_2 < param_1) {
      param_3 = param_1;
    }
    else {
      param_3 = param_2;
    }
  }
  return param_3;
}



// ---- FUN_08015d3e @ 08015d3e

void FUN_08015d3e(undefined4 *param_1,uint param_2)

{
  undefined4 *puVar1;
  
  puVar1 = param_1 + (param_2 & 0xfffffffc);
  for (; param_1 != puVar1; param_1 = param_1 + 4) {
    *param_1 = 0;
    param_1[1] = 0;
    param_1[2] = 0;
    param_1[3] = 0;
  }
  puVar1 = param_1 + (param_2 & 3);
  for (; param_1 != puVar1; param_1 = param_1 + 1) {
    *param_1 = 0;
  }
  return;
}



// ---- FUN_08015d6e @ 08015d6e

float FUN_08015d6e(float param_1,float *param_2)

{
  float fVar1;
  float fVar2;
  float fVar3;
  float fVar4;
  float fVar5;
  float fVar6;
  float fVar7;
  
  fVar2 = DAT_20000000;
  fVar6 = DAT_20000000 * param_1;
  fVar7 = *param_2 * DAT_20000004;
  fVar4 = param_2[1];
  param_2[1] = *param_2;
  fVar3 = DAT_2000000c;
  fVar1 = param_2[2] * DAT_20000008;
  fVar5 = param_2[3];
  param_2[3] = param_2[2];
  fVar7 = fVar6 + fVar7 + fVar2 * fVar4 + fVar1 + fVar3 * fVar5;
  param_2[2] = fVar7;
  *param_2 = param_1;
  return fVar7;
}



// ---- FUN_08015dc4 @ 08015dc4

void FUN_08015dc4(void)

{
  FUN_08015d3e(&DAT_20000010,4);
  FUN_08015d3e(&DAT_20000020,4);
  FUN_08015d3e(&DAT_20000030,4);
  FUN_08015d3e(&DAT_20000040,4);
  FUN_08015d3e(&DAT_20000050,8);
  FUN_08015d3e(&DAT_20000070,4);
  FUN_08015d3e(&DAT_20000080,4);
  FUN_08015d3e(&DAT_20000090,2);
  FUN_08015d3e(&DAT_20000148,0x1000);
  DAT_20000098 = 0x3ff;
  DAT_2000009a = 0x14a;
  DAT_2000009c = 0x6b;
  DAT_2000009e = 0x23;
  DAT_200000a0 = 0x2b9;
  DAT_200000a8 = 0x385;
  DAT_200000a2 = 0x293;
  DAT_200000aa = 0x1a3;
  DAT_200000a4 = 0x1e1;
  DAT_200000ac = 0x169;
  DAT_200000a6 = 0x12d;
  DAT_200000ae = 0xb5;
  DAT_200000b0 = 0;
  DAT_200000b4 = 0;
  DAT_200000c4 = 0;
  DAT_200000c8 = 0;
  DAT_200000d0 = 0;
  DAT_200000d4 = 0;
  DAT_2000d608 = 0x3d4ccccd;
  DAT_200000cc = 0x3f800000;
  DAT_200000d6 = 2;
  DAT_200000dc = 0x3f800000;
  DAT_200000e0 = 0x3f800000;
  DAT_200000b8 = 0x3f400000;
  DAT_200000d8 = 1;
  DAT_200000e4 = 0x3f7f98d6;
  DAT_200000bc = 0x3f000000;
  DAT_200000c0 = 0x3f000000;
  DAT_200000da = 0x14;
  DAT_200000e8 = 0xbf78fdd8;
  DAT_200000d2 = 0x4000;
  DAT_200000db = 9;
  DAT_200000ec = 0x3f7896ae;
  DAT_200000f0 = 0x3f7f150b;
  DAT_200000f4 = 0xbffdfde4;
  DAT_200000f8 = 0x3f7d3ce4;
  DAT_200000fc = 0x3ffdfde4;
  DAT_20000100 = 0xbf7c51ee;
  return;
}



// ---- FUN_08015f44 @ 08015f44

void FUN_08015f44(void)

{
  float fVar1;
  
  DAT_20000108 = DAT_200000bc * 0.70710677;
  DAT_20000114 = -DAT_20000108;
  DAT_2000010c = DAT_20000108;
  DAT_20000124 = DAT_20000108;
  DAT_20000138 = DAT_20000108;
  DAT_20000120 = DAT_20000114;
  DAT_20000130 = DAT_20000114;
  DAT_2000013c = DAT_20000114;
  fVar1 = 1.0 - DAT_200000b4;
  DAT_20000104 = 0;
  DAT_20000000 = DAT_200000b4 * 0.91158 + fVar1 * 0.68928;
  DAT_20000110 = 0;
  DAT_20000118 = 0;
  DAT_2000011c = 0;
  DAT_20000004 = DAT_200000b4 * 1.8232 + fVar1 * 1.3786;
  DAT_20000128 = 0;
  DAT_2000012c = 0;
  DAT_20000134 = 0;
  DAT_20000140 = 0;
  DAT_20000008 = DAT_200000b4 * -1.8153 + fVar1 * -1.2796;
  DAT_2000000c = DAT_200000b4 * -0.83098 + fVar1 * -0.47753;
  DAT_200000c8 = DAT_200000c4 + DAT_200000c8 * 0.99;
  DAT_200000cc = 1.0 - DAT_200000c8;
  return;
}



// ---- FUN_08016040 @ 08016040

void FUN_08016040(undefined4 param_1,undefined4 param_2,int param_3)

{
  ushort uVar1;
  ushort uVar2;
  short sVar3;
  short sVar4;
  short sVar5;
  int *piVar6;
  int iVar7;
  undefined4 extraout_r1;
  int extraout_r2;
  int extraout_r2_00;
  int iVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint in_fpscr;
  float extraout_s0;
  undefined4 extraout_s1;
  undefined4 extraout_s1_00;
  float extraout_s2;
  float extraout_s2_00;
  float extraout_s3;
  undefined4 extraout_s4;
  float extraout_s4_00;
  float extraout_s4_01;
  float extraout_s5;
  float fVar12;
  float extraout_s6;
  float extraout_s7;
  float extraout_s7_00;
  float fVar13;
  float extraout_s8;
  float extraout_s8_00;
  int iVar14;
  float extraout_s9;
  float extraout_s9_00;
  float extraout_s10;
  float extraout_s10_00;
  float extraout_s10_01;
  float fVar15;
  float extraout_s11;
  int iVar16;
  float extraout_s12;
  float fVar17;
  int iVar18;
  float fVar19;
  float fVar20;
  float extraout_s13;
  float fVar21;
  float fVar22;
  float fVar23;
  float extraout_s14;
  float fVar24;
  undefined8 uVar25;
  
  uVar25 = FUN_08015f44();
  fVar12 = 4.656613e-10;
  iVar8 = 0;
  while (iVar7 = (int)((ulonglong)uVar25 >> 0x20), piVar6 = (int *)uVar25, iVar8 < param_3) {
    fVar13 = (float)VectorSignedToFloat(*(undefined4 *)(iVar7 + iVar8 * 4),
                                        (byte)(in_fpscr >> 0x16) & 3);
    VectorSignedToFloat(*(undefined4 *)(iVar7 + iVar8 * 4 + 4),(byte)(in_fpscr >> 0x16) & 3);
    fVar12 = (float)FUN_08015d6e(fVar13 * fVar12,&DAT_20000010);
    fVar17 = *(float *)(extraout_r2 + 0x80);
    sVar3 = *(short *)(extraout_r2 + 0xd0);
    fVar13 = *(float *)(extraout_r2 + 0x84);
    sVar4 = *(short *)(extraout_r2 + 0xd2);
    *(float *)(extraout_r2 + 0x84) = fVar17;
    fVar12 = fVar12 * *(float *)(extraout_r2 + 0xdc);
    sVar5 = *(short *)(extraout_r2 + 0xd4);
    *(float *)(extraout_r2 + 0x80) = fVar12;
    uVar9 = (int)sVar3 >> 0xf;
    *(short *)(extraout_r2 + 0xd0) = *(short *)(extraout_r2 + 0xd6) + sVar3;
    fVar15 = *(float *)(extraout_r2 + 0x8c);
    *(float *)(extraout_r2 + 0x8c) = *(float *)(extraout_r2 + 0x88);
    uVar11 = (int)sVar4 >> 0xf;
    *(short *)(extraout_r2 + 0xd2) = *(short *)(extraout_r2 + 0xd6) + sVar4;
    fVar21 = (float)VectorUnsignedToFloat
                              (((int)sVar3 ^ uVar9) - uVar9 & 0xffff,(byte)(in_fpscr >> 0x16) & 3);
    fVar24 = fVar17 * *(float *)(extraout_r2 + 0xf4) + fVar12 * *(float *)(extraout_r2 + 0xf0) +
             fVar13 * *(float *)(extraout_r2 + 0xf8) +
             *(float *)(extraout_r2 + 0x88) * *(float *)(extraout_r2 + 0xfc) +
             fVar15 * *(float *)(extraout_r2 + 0x100);
    uVar1 = *(ushort *)(extraout_r2 + 0xb0);
    uVar10 = (uint)uVar1;
    *(float *)(extraout_r2 + 0x88) = fVar24;
    uVar9 = (int)sVar5 >> 0xf;
    *(short *)(extraout_r2 + 0xd4) = *(short *)(extraout_r2 + 0xd8) + sVar5;
    fVar12 = (float)VectorUnsignedToFloat
                              (((int)sVar4 ^ uVar11) - uVar11 & 0xffff,(byte)(in_fpscr >> 0x16) & 3)
    ;
    iVar8 = iVar8 + 2;
    fVar17 = (float)VectorSignedToFloat((int)*(char *)(extraout_r2 + 0xda),
                                        (byte)(in_fpscr >> 0x16) & 3);
    fVar15 = (fVar21 / 65535.0) * fVar17;
    fVar17 = (fVar12 / 65535.0) * fVar17;
    fVar12 = (float)VectorUnsignedToFloat
                              (((int)sVar5 ^ uVar9) - uVar9 & 0xffff,(byte)(in_fpscr >> 0x16) & 3);
    fVar22 = (float)VectorSignedToFloat((int)*(char *)(extraout_r2 + 0xdb),
                                        (byte)(in_fpscr >> 0x16) & 3);
    iVar18 = (int)fVar17;
    fVar22 = (fVar12 / 65535.0) * fVar22;
    iVar16 = (int)fVar15;
    iVar14 = (int)fVar22;
    iVar7 = (uint)*(ushort *)(extraout_r2 + 0x98) - iVar16;
    uVar9 = *(ushort *)(extraout_r2 + 0x9a) + uVar10 + iVar18;
    uVar11 = *(ushort *)(extraout_r2 + 0x9c) + uVar10 + iVar14;
    fVar13 = *(float *)(&DAT_20000154 + (*(ushort *)(extraout_r2 + 0x9e) + uVar10 & 0x3ff) * 0x10);
    fVar12 = (float)VectorSignedToFloat(iVar16,(byte)(in_fpscr >> 0x16) & 3);
    fVar21 = (float)VectorSignedToFloat(iVar18,(byte)(in_fpscr >> 0x16) & 3);
    fVar15 = fVar15 - fVar12;
    fVar12 = (float)VectorSignedToFloat(iVar14,(byte)(in_fpscr >> 0x16) & 3);
    fVar17 = fVar17 - fVar21;
    fVar22 = fVar22 - fVar12;
    fVar21 = fVar15 * *(float *)(&DAT_20000148 + (iVar7 + -1 + uVar10 & 0x3ff) * 0x10) +
             (1.0 - fVar15) * *(float *)(&DAT_20000148 + (uVar10 + iVar7 & 0x3ff) * 0x10);
    fVar12 = *(float *)(extraout_r2 + 0xe8);
    fVar19 = fVar17 * *(float *)(&DAT_2000014c + (uVar9 + 1 & 0x3ff) * 0x10) +
             (1.0 - fVar17) * *(float *)(&DAT_2000014c + (uVar9 & 0x3ff) * 0x10);
    fVar23 = fVar22 * *(float *)(&DAT_20000150 + (uVar11 + 1 & 0x3ff) * 0x10) +
             (1.0 - fVar22) * *(float *)(&DAT_20000150 + (uVar11 & 0x3ff) * 0x10);
    fVar15 = fVar24 + fVar21 * *(float *)(extraout_r2 + 0x104) +
             fVar19 * *(float *)(extraout_r2 + 0x108) + fVar23 * *(float *)(extraout_r2 + 0x10c) +
             fVar13 * *(float *)(extraout_r2 + 0x110);
    fVar17 = fVar24 + fVar21 * *(float *)(extraout_r2 + 0x114) +
             fVar19 * *(float *)(extraout_r2 + 0x118) + fVar23 * *(float *)(extraout_r2 + 0x11c) +
             fVar13 * *(float *)(extraout_r2 + 0x120);
    fVar22 = fVar24 + fVar21 * *(float *)(extraout_r2 + 0x124) +
             fVar19 * *(float *)(extraout_r2 + 0x128) + fVar23 * *(float *)(extraout_r2 + 300) +
             fVar13 * *(float *)(extraout_r2 + 0x130);
    fVar20 = *(float *)(extraout_r2 + 0x50);
    *(float *)(extraout_r2 + 0x50) = fVar15;
    fVar24 = fVar24 + fVar21 * *(float *)(extraout_r2 + 0x134) +
             fVar19 * *(float *)(extraout_r2 + 0x138) + fVar23 * *(float *)(extraout_r2 + 0x13c) +
             fVar13 * *(float *)(extraout_r2 + 0x140);
    fVar23 = *(float *)(extraout_r2 + 0xe4);
    fVar13 = *(float *)(extraout_r2 + 0xec);
    fVar19 = fVar23 * fVar15 + fVar12 * fVar20 + fVar13 * *(float *)(extraout_r2 + 0x54);
    fVar15 = *(float *)(extraout_r2 + 0x58);
    *(float *)(extraout_r2 + 0x58) = fVar17;
    fVar21 = *(float *)(extraout_r2 + 0x60);
    *(float *)(extraout_r2 + 0x54) = fVar19;
    fVar20 = fVar23 * fVar17 + fVar12 * fVar15 + fVar13 * *(float *)(extraout_r2 + 0x5c);
    *(float *)(extraout_r2 + 0x5c) = fVar20;
    *(float *)(extraout_r2 + 0x60) = fVar22;
    fVar17 = *(float *)(extraout_r2 + 0x68);
    fVar15 = *(float *)(extraout_r2 + 0x78);
    *(float *)(extraout_r2 + 0x68) = fVar24;
    fVar21 = fVar23 * fVar22 + fVar12 * fVar21 + fVar13 * *(float *)(extraout_r2 + 100);
    *(float *)(extraout_r2 + 100) = fVar21;
    fVar19 = fVar19 + *(float *)(extraout_r2 + 0x70) * 0.9;
    fVar17 = fVar23 * fVar24 + fVar12 * fVar17 + fVar13 * *(float *)(extraout_r2 + 0x6c);
    fVar12 = *(float *)(extraout_r2 + 0x74);
    fVar13 = *(float *)(extraout_r2 + 0x7c);
    *(float *)(extraout_r2 + 0x6c) = fVar17;
    fVar20 = fVar20 + fVar12 * 0.7;
    fVar21 = fVar21 + fVar15 * 0.5;
    fVar17 = fVar17 + fVar13 * 0.3;
    *(float *)(&DAT_20000148 + (uVar10 & 0x3ff) * 0x10) =
         *(float *)(extraout_r2 + 0x70) - fVar19 * 0.9;
    iVar7 = (uVar10 & 0x3ff) * 0x10;
    uVar2 = *(ushort *)(extraout_r2 + 0xa0);
    *(float *)(extraout_r2 + 0x78) = fVar21;
    *(float *)(&DAT_20000150 + iVar7) = fVar15 - fVar21 * 0.5;
    *(float *)(&DAT_20000154 + iVar7) = fVar13 - fVar17 * 0.3;
    *(float *)(&DAT_2000014c + iVar7) = fVar12 - fVar20 * 0.7;
    fVar12 = *(float *)(&DAT_20000148 + (uVar2 + uVar10 & 0x3ff) * 0x10);
    *(float *)(extraout_r2 + 0x70) = fVar19;
    fVar13 = *(float *)(&DAT_2000014c + (*(ushort *)(extraout_r2 + 0xa2) + uVar10 & 0x3ff) * 0x10);
    *(float *)(extraout_r2 + 0x74) = fVar20;
    fVar15 = *(float *)(&DAT_20000150 + (*(ushort *)(extraout_r2 + 0xa4) + uVar10 & 0x3ff) * 0x10);
    *(float *)(extraout_r2 + 0x7c) = fVar17;
    fVar15 = *(float *)(extraout_r2 + 0xe0) *
             (fVar12 + fVar13 + fVar15 +
             *(float *)(&DAT_20000154 + (*(ushort *)(extraout_r2 + 0xa6) + uVar10 & 0x3ff) * 0x10));
    fVar17 = *(float *)(extraout_r2 + 0xe0) *
             (*(float *)(&DAT_20000148 + (*(ushort *)(extraout_r2 + 0xa8) + uVar10 & 0x3ff) * 0x10)
              + *(float *)(&DAT_2000014c + (*(ushort *)(extraout_r2 + 0xaa) + uVar10 & 0x3ff) * 0x10
                          ) +
              *(float *)(&DAT_20000150 + (*(ushort *)(extraout_r2 + 0xac) + uVar10 & 0x3ff) * 0x10)
             + *(float *)(&DAT_20000154 + (*(ushort *)(extraout_r2 + 0xae) + uVar10 & 0x3ff) * 0x10)
             );
    fVar13 = ABS(fVar15);
    in_fpscr = in_fpscr & 0xfffffff;
    fVar12 = 0.9623506;
    if (fVar13 <= *(float *)(extraout_r2 + 0x90)) {
      fVar12 = 0.99923277;
    }
    fVar13 = fVar13 + (*(float *)(extraout_r2 + 0x90) - fVar13) * fVar12;
    fVar21 = *(float *)(extraout_r2 + 0xb8);
    *(float *)(extraout_r2 + 0x90) = fVar13;
    if (fVar21 < fVar13) {
      fVar12 = fVar21 / fVar13;
    }
    fVar22 = ABS(fVar17);
    if (fVar21 < fVar13) {
      fVar15 = fVar15 * fVar12;
    }
    fVar13 = *(float *)(extraout_r2 + 0x94) - fVar22;
    fVar12 = 0.9623506;
    if (fVar22 <= *(float *)(extraout_r2 + 0x94)) {
      fVar12 = 0.99923277;
    }
    fVar22 = fVar22 + fVar13 * fVar12;
    *(ushort *)(extraout_r2 + 0xb0) = uVar1 - 1;
    if (fVar21 < fVar22) {
      fVar13 = fVar21 / fVar22;
    }
    *(float *)(extraout_r2 + 0x94) = fVar22;
    if (fVar21 < fVar22) {
      fVar17 = fVar17 * fVar13;
    }
    fVar12 = (float)FUN_08015d6e(fVar15,0x3f666666,0x3f333333,0x3f000000,fVar17,&DAT_20000020);
    FUN_08015d6e(extraout_s4,extraout_s1,fVar12 * 1.5,&DAT_20000030);
    FUN_08015d6e(0,&DAT_20000020);
    FUN_08015d6e(0,&DAT_20000030);
    fVar13 = (extraout_s2 + extraout_s5) * extraout_s3;
    fVar12 = (extraout_s5 - extraout_s2) * *(float *)(extraout_r2_00 + 0xc0);
    FUN_08015cf4(*(float *)(extraout_r2_00 + 0xcc) * extraout_s8 +
                 (fVar13 - fVar12) * *(float *)(extraout_r2_00 + 200),extraout_s1_00,fVar13 + fVar12
                 ,extraout_s3,
                 (extraout_s4_00 + extraout_s0 * extraout_s9) * extraout_s3 -
                 (extraout_s0 * extraout_s9 - extraout_s4_00) * *(float *)(extraout_r2_00 + 0xc0));
    FUN_08015cf4(extraout_s8_00 + extraout_s10 * extraout_s2_00);
    FUN_08015cf4(extraout_s11 * extraout_s7 + extraout_s10_00 * extraout_s4_01);
    fVar12 = (float)FUN_08015cf4(extraout_s7_00 + extraout_s10_01 * extraout_s9_00);
    uVar25 = CONCAT44(extraout_r1,piVar6 + 4);
    *piVar6 = (int)-(extraout_s12 * 2.1474836e+09);
    piVar6[1] = (int)-(extraout_s13 * 2.1474836e+09);
    piVar6[2] = (int)-(extraout_s14 * 2.1474836e+09);
    piVar6[3] = (int)-(fVar12 * 2.1474836e+09);
    fVar12 = extraout_s6;
  }
  return;
}



// ---- FUN_08016652 @ 08016652

void FUN_08016652(int param_1)

{
  undefined4 uVar1;
  float fVar2;
  float fVar3;
  undefined8 uVar4;
  
  if (DAT_20000144 == param_1) {
    return;
  }
  DAT_20000144 = param_1;
  uVar4 = FUN_0801a1a4();
  FUN_0801a298((int)uVar4,(int)((ulonglong)uVar4 >> 0x20),0,0x3df00000);
  uVar1 = FUN_0801a6bc();
  fVar2 = (float)FUN_08015d1c(uVar1,0,0x3f800000);
  if (0.25 <= fVar2) {
    if (fVar2 < 0.75) {
      fVar3 = fVar2 * 0.5 + 0.375;
    }
    else {
      fVar3 = fVar2 * 1.75 - 0.75;
    }
  }
  else {
    fVar3 = (float)FUN_08015d1c(fVar2 + fVar2,0,0x3f000000);
  }
  DAT_200000c4 = fVar3 * 0.01;
  DAT_200000bc = fVar2 * 0.2 + 0.79;
  DAT_200000c0 = FUN_08015cf4(fVar2 + fVar2);
  DAT_200000b8 = 0.75 - fVar2 * 0.5;
  DAT_200000b4 = FUN_08015d1c((fVar2 - 0.25) * 1.3 - 0.3,0,0x3f800000);
  if (0.25 < fVar2) {
    fVar3 = 1.0 - (fVar2 - 0.25) * 1.325 * 0.8;
  }
  else {
    fVar3 = 1.0;
  }
  DAT_200000dc = FUN_08015d1c(fVar3,0x3e4ccccd,0x3f800000);
  if (fVar2 <= 0.5) {
    DAT_200000e0 = 0x3f000000;
  }
  else {
    DAT_200000e0 = FUN_08015d1c(0.5 - ((fVar2 - 0.5) + (fVar2 - 0.5)) * 0.1,0x3e99999a,0x3f800000);
  }
  return;
}



// ---- FUN_080167f4 @ 080167f4

void FUN_080167f4(void)

{
  DAT_2000d60c = 1;
  return;
}



// ---- FUN_08016800 @ 08016800

void FUN_08016800(void)

{
  FUN_080004ea(&DAT_2000d60d,10,0xff);
  return;
}



// ---- FUN_08016810 @ 08016810

void FUN_08016810(uint param_1,uint param_2)

{
  undefined1 uVar1;
  uint uVar2;
  int iVar3;
  
  iVar3 = 0;
  while ((byte)(&DAT_0801b6d9)[iVar3 * 2] != param_1) {
    iVar3 = iVar3 + 1;
    if (iVar3 == 10) {
      return;
    }
  }
  if ((param_2 & 0x80) != 0) {
    param_2 = 0x7f;
  }
  if ((byte)(&DAT_2000d60d)[iVar3] == param_2) {
    return;
  }
  (&DAT_2000d60d)[iVar3] = (char)param_2;
  if (DAT_2000d60c == '\0') {
    return;
  }
  uVar2 = thunk_FUN_08017838();
  uVar1 = (&DAT_0801b6d8)[iVar3 * 2];
  if ((DAT_2000d633 == '\0') || (DAT_2000db40 != '\0')) {
    return;
  }
  FUN_080169fc(uVar2 & 0xf | 0xb0);
  FUN_080169fc(uVar1);
  FUN_080169fc(param_2 & 0x7f);
  return;
}



// ---- FUN_08016860 @ 08016860

void FUN_08016860(uint param_1)

{
  uint uVar1;
  
  if (DAT_2000d60c == '\0') {
    return;
  }
  uVar1 = thunk_FUN_08017838();
  if ((DAT_2000d633 == '\0') || (DAT_2000db40 != '\0')) {
    return;
  }
  FUN_080169fc(uVar1 | 0x90);
  FUN_080169fc(param_1 & 0x7f);
  FUN_080169fc(0x7f);
  return;
}



// ---- FUN_08016880 @ 08016880

void FUN_08016880(uint param_1)

{
  uint uVar1;
  
  if (DAT_2000d60c == '\0') {
    return;
  }
  uVar1 = thunk_FUN_08017838();
  if ((DAT_2000d633 == '\0') || (DAT_2000db40 != '\0')) {
    return;
  }
  FUN_080169fc(uVar1 | 0x80);
  FUN_080169fc(param_1 & 0x7f);
  FUN_080169fc(0);
  return;
}



// ---- FUN_080168a0 @ 080168a0

void FUN_080168a0(int param_1,uint param_2,uint param_3)

{
  int iVar1;
  
  iVar1 = thunk_FUN_08017838();
  if (iVar1 == param_1) {
    if ((param_3 & 0x80) != 0) {
      param_3 = 0x7f;
    }
    iVar1 = 0;
    do {
      if ((byte)(&DAT_0801b6d8)[iVar1 * 2] == param_2) {
        FUN_080140d8((&DAT_0801b6d9)[iVar1 * 2],param_3 >> 4 | param_3 << 3,0);
        return;
      }
      iVar1 = iVar1 + 1;
    } while (iVar1 != 10);
  }
  return;
}



// ---- thunk_FUN_080136e8 @ 080168ea

void thunk_FUN_080136e8(void)

{
  if (DAT_2000d3a8 == '\x10') {
    FUN_08013648();
    DAT_2000d3b1 = 0xff;
  }
  FUN_080004e8(&DAT_2000d369,8);
  DAT_2000d368 = 0;
  return;
}



// ---- FUN_080168ee @ 080168ee

void FUN_080168ee(int param_1,int param_2,undefined4 param_3)

{
  undefined1 uVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  undefined4 extraout_r3;
  undefined4 unaff_r4;
  undefined4 unaff_r5;
  undefined4 unaff_r6;
  uint uVar7;
  bool bVar8;
  undefined4 uVar9;
  
  iVar3 = thunk_FUN_08017838();
  if (iVar3 != param_1) {
    return;
  }
  uVar9 = extraout_r3;
  FUN_08012708(param_2,param_3);
  if (DAT_2000d368 == 8) {
    FUN_08012708(DAT_2000d369);
  }
  uVar6 = (uint)DAT_2000d368;
  DAT_2000d368 = DAT_2000d368 + 1;
  uVar1 = (undefined1)param_2;
  (&DAT_2000d369)[uVar6] = uVar1;
  if (DAT_2000d3a8 == '\x11') {
    return;
  }
  if (((DAT_2000d3af == '\0') && (DAT_2000d3ad != '\0')) && (DAT_2000d365 == '\0')) {
    FUN_08012250();
  }
  uVar6 = (uint)DAT_2000e100;
  param_2 = param_2 - DAT_2000e101;
  if (uVar6 == 0xd) {
    param_2 = 0x78 - param_2;
  }
  if (uVar6 == 0xd) {
    uVar6 = 0;
  }
  uVar5 = (uint)(byte)(&DAT_2000d377)[uVar6];
  iVar3 = param_2 / 0xc + -5;
  uVar4 = 0;
  while (((param_2 % 0xc != (int)(char)(&DAT_0801ac5e)[uVar4 + (byte)(&DAT_2000d385)[uVar6]] &&
          (uVar7 = uVar4 + 1, uVar5 != uVar7)) &&
         ((int)(char)(&DAT_0801ac5e)[uVar7 + (byte)(&DAT_2000d385)[uVar6]] <= param_2 % 0xc))) {
    uVar4 = uVar7;
  }
  uVar4 = uVar4 + 3;
  iVar2 = iVar3;
  if (iVar3 < -1) {
    do {
      if ((int)uVar4 < (int)uVar5) {
        iVar3 = -1;
        break;
      }
      iVar3 = iVar2 + 1;
      bVar8 = iVar2 != -2;
      uVar4 = uVar4 - uVar5;
      iVar2 = iVar3;
    } while (bVar8);
  }
  else if (1 < iVar3) {
    do {
      uVar6 = uVar5 + uVar4;
      if (0xf < (int)uVar6) {
        iVar3 = 1;
        goto LAB_08012ad0;
      }
      iVar3 = iVar3 + -1;
      uVar4 = uVar6;
    } while (iVar3 != 1);
    iVar3 = 1;
  }
LAB_08012ad0:
  FUN_080129ec((int)(char)iVar3,uVar4 & 0xff,0x10,uVar5,uVar9,unaff_r4,unaff_r5,unaff_r6);
  DAT_2000d3b1 = uVar1;
  if (DAT_2000d365 == '\0') {
    return;
  }
  FUN_0801261c();
  return;
}



// ---- FUN_0801690c @ 0801690c

void FUN_0801690c(int param_1,uint param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  undefined4 unaff_r4;
  undefined4 unaff_r5;
  uint uVar7;
  bool bVar8;
  
  iVar3 = thunk_FUN_08017838();
  if (iVar3 != param_1) {
    return;
  }
  FUN_08012708();
  if ((DAT_2000d3a8 == '\x10') && (DAT_2000d3b1 == param_2)) {
    FUN_08013648();
    if (DAT_2000d368 != 0) {
      bVar1 = (&DAT_2000d368)[DAT_2000d368];
      uVar5 = (uint)DAT_2000e100;
      iVar3 = (uint)bVar1 - (int)DAT_2000e101;
      if (uVar5 == 0xd) {
        iVar3 = 0x78 - iVar3;
      }
      if (uVar5 == 0xd) {
        uVar5 = 0;
      }
      uVar6 = (uint)(byte)(&DAT_2000d377)[uVar5];
      iVar2 = iVar3 / 0xc + -5;
      uVar4 = 0;
      while (((iVar3 % 0xc != (int)(char)(&DAT_0801ac5e)[uVar4 + (byte)(&DAT_2000d385)[uVar5]] &&
              (uVar7 = uVar4 + 1, uVar6 != uVar7)) &&
             ((int)(char)(&DAT_0801ac5e)[uVar7 + (byte)(&DAT_2000d385)[uVar5]] <= iVar3 % 0xc))) {
        uVar4 = uVar7;
      }
      uVar4 = uVar4 + 3;
      iVar3 = iVar2;
      if (iVar2 < -1) {
        do {
          if ((int)uVar4 < (int)uVar6) {
            iVar2 = -1;
            break;
          }
          iVar2 = iVar3 + 1;
          bVar8 = iVar3 != -2;
          uVar4 = uVar4 - uVar6;
          iVar3 = iVar2;
        } while (bVar8);
      }
      else if (1 < iVar2) {
        do {
          uVar5 = uVar6 + uVar4;
          if (0xf < (int)uVar5) {
            iVar2 = 1;
            goto LAB_08012ad0;
          }
          iVar2 = iVar2 + -1;
          uVar4 = uVar5;
        } while (iVar2 != 1);
        iVar2 = 1;
      }
LAB_08012ad0:
      FUN_080129ec((int)(char)iVar2,uVar4 & 0xff,0x10,uVar6,param_4,unaff_r4,unaff_r5);
      DAT_2000d3b1 = bVar1;
      if (DAT_2000d365 == '\0') {
        return;
      }
      FUN_0801261c();
      return;
    }
    DAT_2000d3b1 = 0xff;
  }
  return;
}



// ---- FUN_08016928 @ 08016928

bool FUN_08016928(byte param_1)

{
  if (DAT_2000d628 == 0) {
    DAT_2000d62c = param_1;
  }
  else {
    *DAT_2000d61c = param_1 | DAT_2000d62c << 7;
    DAT_2000d620 = DAT_2000d620 + -1;
    DAT_2000d624 = DAT_2000d624 + 1;
    DAT_2000d62c = DAT_2000d62c >> 1;
    DAT_2000d61c = DAT_2000d61c + 1;
  }
  DAT_2000d628 = DAT_2000d628 + 1 & 7;
  return DAT_2000d620 == 0;
}



// ---- FUN_08016968 @ 08016968

void FUN_08016968(void)

{
  DAT_2000d618 = 0;
  DAT_2000d619 = 0;
  DAT_2000d630 = 0;
  return;
}



// ---- FUN_08016978 @ 08016978

void FUN_08016978(int param_1,int param_2,int param_3)

{
  DAT_2000d633 = param_3 != 0;
  DAT_2000d632 = param_2 != 0;
  DAT_2000d634 = 500;
  DAT_2000d631 = param_1 != 0;
  USART1_BRR = 0xa5e;
  USART1_CR2 = 0;
  NVIC_IPR9._1_1_ = 0x20;
  NVIC_ISER1 = 0x20;
  USART1_CR1 = 0x202c;
  return;
}



// ---- USART1_IRQHandler @ 080169dc

void USART1_IRQHandler(void)

{
  dword dVar1;
  
  dVar1 = USART1_DR;
  (&DAT_2000d63a)[DAT_2000d638] = (char)dVar1;
  DAT_2000d638 = DAT_2000d638 + 1 & 0x3ff;
  return;
}



// ---- FUN_080169fc @ 080169fc

void FUN_080169fc(undefined1 param_1)

{
  uint uVar1;
  uint uVar2;
  
  uVar1 = (uint)DAT_2000da3a;
  uVar2 = uVar1 + 1 & 0xff;
  if (DAT_2000da3c != uVar2) {
    DAT_2000da3a = (ushort)uVar2;
    (&DAT_2000da3e)[uVar1] = param_1;
  }
  return;
}



// ---- FUN_08016a20 @ 08016a20

void FUN_08016a20(void)

{
  uint uVar1;
  
  FUN_080169fc(0x4e);
  FUN_080169fc(1);
  FUN_080169fc(0);
  FUN_080169fc(0);
  uVar1 = FUN_08017168();
  FUN_080169fc((uVar1 & 0x7fff) >> 8);
  FUN_080169fc(0);
  FUN_080169fc(uVar1 & 0x7f);
  FUN_080169fc(0);
  return;
}



// ---- FUN_08016a60 @ 08016a60

void FUN_08016a60(void)

{
  uint uVar1;
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  undefined4 in_r3;
  
  FUN_080169fc(0xf0);
  FUN_080169fc(0x42);
  uVar1 = thunk_FUN_08017838();
  FUN_080169fc(uVar1 & 0xf | 0x30);
  FUN_080169fc(0);
  FUN_080169fc(1);
  FUN_080169fc(0x4e,extraout_r1,extraout_r2,in_r3);
  return;
}



// ---- FUN_08016a94 @ 08016a94

void FUN_08016a94(void)

{
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  undefined4 in_r3;
  
  FUN_08016a60();
  FUN_080169fc(0x26);
  FUN_080169fc(0xf7,extraout_r1,extraout_r2,in_r3);
  return;
}



// ---- FUN_08016aaa @ 08016aaa

undefined1 FUN_08016aaa(void)

{
  undefined1 uVar1;
  uint uVar2;
  
  uVar2 = (uint)DAT_2000db3e;
  if (DAT_2000d638 == uVar2) {
    uVar1 = 0xff;
  }
  else {
    DAT_2000db3e = DAT_2000db3e + 1 & 0x3ff;
    uVar1 = (&DAT_2000d63a)[uVar2];
  }
  return uVar1;
}



// ---- FUN_08016b68 @ 08016b68

void FUN_08016b68(void)

{
  DAT_2000db41 = 1;
  return;
}



// ---- FUN_08016b78 @ 08016b78

void FUN_08016b78(void)

{
  bool bVar1;
  dword dVar2;
  byte bVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  short sVar7;
  undefined1 uVar8;
  byte bVar9;
  undefined4 in_r3;
  uint uVar10;
  uint uVar11;
  
  uVar4 = FUN_08016aaa();
  if (uVar4 == 0xff) goto switchD_08016bae_caseD_c;
  FUN_08017858();
  bVar3 = DAT_2000d62d;
  if (DAT_2000db42 != 0) {
    DAT_2000db42 = 800;
  }
  bVar9 = (byte)uVar4;
  if ((int)(uVar4 << 0x18) < 0) {
    if (uVar4 < 0xf0) {
      DAT_2000de44 = 1;
      DAT_2000de45 = bVar9;
      FUN_08016968();
      if (((uVar4 & 0xf0) == 0xc0) || ((uVar4 & 0xf0) == 0xd0)) {
        DAT_2000de48 = 2;
      }
      else {
        DAT_2000de48 = 3;
      }
      goto switchD_08016bae_caseD_c;
    }
    if (uVar4 < 0xf8) {
      DAT_2000de45 = 0;
      DAT_2000de44 = 0;
      switch(uVar4) {
      case 0xf0:
        DAT_2000d630 = '\x01';
        DAT_2000d618 = '\0';
        DAT_2000d619 = '\x01';
        goto LAB_08016e54;
      case 0xf1:
      case 0xf2:
        DAT_2000de48 = 3;
        break;
      case 0xf3:
        DAT_2000de48 = 2;
        break;
      default:
        goto switchD_08016e32_caseD_f4;
      case 0xf7:
        if (DAT_2000d619 == '\x10') {
switchD_08016e86_caseD_7:
          FUN_08016a94();
          goto switchD_08016e32_caseD_f4;
        }
        if (DAT_2000d619 != '\x11') {
          if ((DAT_2000d619 == '\0') && (DAT_2000d618 == '\a')) goto switchD_08016e86_caseD_7;
          goto switchD_08016e32_caseD_f4;
        }
        switch(DAT_2000d618) {
        case '\x01':
          FUN_080169fc(0xf0);
          FUN_080169fc(0x7e);
          uVar4 = thunk_FUN_08017838();
          FUN_080169fc(uVar4 & 0xf);
          FUN_080169fc(6);
          FUN_080169fc(2);
          bVar3 = 0x42;
          goto LAB_08016ece;
        case '\x02':
          FUN_080169fc(0xf0);
          FUN_080169fc(0x42);
          FUN_080169fc(0x50);
          FUN_080169fc(1);
          uVar4 = thunk_FUN_08017838();
          FUN_080169fc(uVar4 & 0xf);
LAB_08016ece:
          FUN_080169fc(bVar3);
          FUN_08016a20();
          FUN_080169fc(0xf7);
          break;
        case '\x03':
          FUN_08016a60();
          FUN_080169fc(0x40);
LAB_08016f16:
          DAT_2000de4c = (byte *)FUN_08013f48();
          goto LAB_08016f1a;
        case '\x04':
          FUN_08016a60();
          FUN_080169fc(0x4c);
          FUN_080169fc(bVar3 & 0x7f);
          if (0xf < bVar3) goto LAB_08016f16;
          DAT_2000de4c = (byte *)FUN_08001974(bVar3);
LAB_08016f1a:
          DAT_2000de50 = 0x300;
          DAT_2000de54 = 0;
          DAT_2000db40 = '\x01';
          break;
        case '\x05':
          FUN_08016a60();
          FUN_080169fc(0x23);
          FUN_080169fc(0xf7);
          FUN_08013f98(&DAT_2000db44);
          break;
        case '\x06':
          FUN_08016a60();
          FUN_080169fc(0x23);
          FUN_080169fc(0xf7);
          FUN_08013f5c(DAT_2000d62d,&DAT_2000db44);
          break;
        case '\a':
          goto switchD_08016e86_caseD_7;
        }
        goto switchD_08016e32_caseD_f4;
      }
      DAT_2000de44 = 1;
switchD_08016e32_caseD_f4:
      FUN_08016968();
LAB_08016e54:
      if (DAT_2000de44 != 0) {
        DAT_2000de45 = bVar9;
      }
      goto switchD_08016bae_caseD_c;
    }
    switch(uVar4) {
    case 0xf8:
      if (DAT_2000d631 != '\0') {
        FUN_08011c0c();
      }
    default:
      goto switchD_08016bae_caseD_c;
    case 0xfa:
      if (DAT_2000d631 == '\0') goto switchD_08016bae_caseD_c;
      FUN_0801258c();
      FUN_08012250();
      break;
    case 0xfb:
      if (DAT_2000d631 == '\0') goto switchD_08016bae_caseD_c;
      FUN_0801258c();
      FUN_08012400();
      break;
    case 0xfc:
      if (DAT_2000d631 == '\0') goto switchD_08016bae_caseD_c;
      FUN_080123a8();
      break;
    case 0xfe:
      DAT_2000db42 = 800;
      goto switchD_08016bae_caseD_c;
    }
    FUN_08015ba8();
    goto switchD_08016bae_caseD_c;
  }
  if (DAT_2000d630 == '\0') {
    if (DAT_2000de44 == 0) {
      DAT_2000de44 = 1;
    }
    uVar4 = DAT_2000de44 + 1;
    (&DAT_2000de45)[DAT_2000de44] = bVar9;
    DAT_2000de44 = (byte)uVar4;
    if ((uint)DAT_2000de48 != (uVar4 & 0xff)) goto switchD_08016bae_caseD_c;
    if (DAT_2000de45 < 0xf0) {
      if (DAT_2000d632 != '\0') {
        bVar3 = DAT_2000de45 & 0xf;
        bVar9 = DAT_2000de45 & 0xf0;
        if (bVar9 == 0x90) {
          if (DAT_2000de47 == 0) {
LAB_08016d80:
            FUN_0801690c(bVar3,DAT_2000de46 & 0x7f);
          }
          else {
            FUN_080168ee(bVar3,DAT_2000de46 & 0x7f,DAT_2000de47,0x90,in_r3);
          }
        }
        else if (bVar9 == 0xb0) {
          FUN_080168a0(bVar3,DAT_2000de46,DAT_2000de47);
        }
        else if (bVar9 == 0x80) goto LAB_08016d80;
      }
    }
    else if ((DAT_2000de45 == 0xf2) && (DAT_2000d631 != '\0')) {
      uVar6 = (uint)DAT_2000de46;
      uVar4 = (uint)DAT_2000de47;
      if (DAT_2000db40 == '\0') {
        FUN_080169fc(0xf2);
        FUN_080169fc(uVar6);
        FUN_080169fc(uVar4);
      }
      FUN_080124a8(uVar6 & 0x7f | (uVar4 & 0x7f) << 7);
      FUN_08015ba8();
    }
    DAT_2000de44 = 0;
    goto switchD_08016bae_caseD_c;
  }
  switch(DAT_2000d619) {
  case '\x01':
    if (uVar4 == 0x7e) {
      DAT_2000d619 = '\x02';
    }
    else {
      if (uVar4 != 0x42) goto LAB_08016ca8;
      DAT_2000d619 = '\x05';
    }
    break;
  case '\x02':
    uVar6 = thunk_FUN_08017838();
    if ((uVar4 != uVar6) && (uVar4 != 0x7f)) goto LAB_08016ca8;
    DAT_2000d619 = '\x03';
    break;
  case '\x03':
    if (uVar4 != 6) goto LAB_08016ca8;
    DAT_2000d619 = '\x04';
    break;
  case '\x04':
    if (uVar4 == 1) {
      DAT_2000d618 = '\x01';
      goto LAB_08016c52;
    }
    goto LAB_08016ca8;
  case '\x05':
    if (uVar4 == 0x50) {
      DAT_2000d619 = '\x06';
    }
    else {
      if (((uVar4 & 0x70) != 0x30) || (uVar6 = thunk_FUN_08017838(), (uVar4 & 0xf) != uVar6))
      goto LAB_08016ca8;
      DAT_2000d619 = '\b';
    }
    break;
  case '\x06':
    if (uVar4 != 0) goto LAB_08016ca8;
    DAT_2000d619 = '\a';
    break;
  case '\a':
    DAT_2000d618 = '\x02';
    DAT_2000d62d = bVar9;
    goto LAB_08016c52;
  case '\b':
    if (uVar4 != 0) goto LAB_08016ca8;
    DAT_2000d619 = '\t';
    break;
  case '\t':
    if (uVar4 != 1) goto LAB_08016ca8;
    DAT_2000d619 = '\n';
    break;
  case '\n':
    if (uVar4 != 0x4e) goto LAB_08016ca8;
    DAT_2000d619 = '\v';
    break;
  case '\v':
    if (uVar4 == 0x1c) {
      DAT_2000d619 = '\r';
    }
    else {
      if (uVar4 < 0x1d) {
        if (uVar4 != 0x10) goto LAB_08016ca4;
        DAT_2000d618 = '\x03';
        goto LAB_08016c52;
      }
      if (uVar4 == 0x40) {
        DAT_2000d619 = '\x0e';
        FUN_08013c34(0);
        goto switchD_08016bae_caseD_c;
      }
      if (uVar4 != 0x4c) goto LAB_08016ca4;
      DAT_2000d619 = '\x0f';
    }
    break;
  default:
    goto switchD_08016bae_caseD_c;
  case '\r':
    if (uVar4 < 0x10) {
      DAT_2000d618 = '\x04';
      DAT_2000d62d = bVar9;
    }
    else {
      DAT_2000d618 = '\a';
    }
    goto LAB_08016c52;
  case '\x0e':
    DAT_2000d618 = '\x05';
    DAT_2000d61c = &DAT_2000db44;
    DAT_2000d620 = 0x300;
    DAT_2000d624 = 0;
    DAT_2000d628 = 0;
    DAT_2000d62c = 0;
    iVar5 = FUN_08016928(uVar4);
    if (iVar5 != 0) goto LAB_08016c52;
    DAT_2000d619 = '\x10';
    break;
  case '\x0f':
    if (uVar4 < 0x10) {
      DAT_2000d618 = '\x06';
      DAT_2000d619 = '\x10';
      DAT_2000d61c = &DAT_2000db44;
      DAT_2000d620 = 0x300;
      DAT_2000d624 = 0;
      DAT_2000d628 = 0;
      DAT_2000d62c = 0;
      DAT_2000d62d = bVar9;
      goto switchD_08016bae_caseD_c;
    }
LAB_08016ca4:
    DAT_2000d618 = '\a';
LAB_08016ca8:
    DAT_2000d619 = '\0';
    break;
  case '\x10':
    iVar5 = FUN_08016928(uVar4);
    if (iVar5 == 0) goto switchD_08016bae_caseD_c;
LAB_08016c52:
    DAT_2000d619 = '\x11';
    break;
  case '\x11':
    DAT_2000d618 = '\a';
    goto switchD_08016bae_caseD_c;
  }
switchD_08016bae_caseD_c:
  uVar4 = (uint)DAT_2000da3c;
  if ((DAT_2000db40 != '\0') && (0x7f < (uVar4 - DAT_2000da3a & 0xff) - 1)) {
    if (DAT_2000de50 == 0) {
      FUN_080169fc(0xf7);
      DAT_2000db40 = '\0';
    }
    else {
      if (DAT_2000de54 == 0) {
        uVar10 = DAT_2000de50;
        if (6 < DAT_2000de50) {
          uVar10 = 7;
        }
        uVar6 = 0;
        for (uVar11 = 0; (int)uVar11 < (int)uVar10; uVar11 = uVar11 + 1) {
          uVar6 = uVar6 | (uint)(DAT_2000de4c[uVar11] >> 7) << (uVar11 & 0xff) & 0xff;
        }
      }
      else {
        DAT_2000de50 = DAT_2000de50 - 1;
        uVar6 = *DAT_2000de4c & 0x7f;
        DAT_2000de4c = DAT_2000de4c + 1;
      }
      DAT_2000de54 = DAT_2000de54 + 1 & 0xf7;
      FUN_080169fc(uVar6);
    }
  }
  bVar1 = false;
  sVar7 = DAT_2000d634;
  uVar8 = DAT_2000d636;
  do {
    if (DAT_2000da3a == uVar4) {
      if (bVar1) {
        DAT_2000da3c = DAT_2000da3a;
LAB_08017066:
        DAT_2000d634 = sVar7;
        DAT_2000d636 = uVar8;
      }
LAB_0801706a:
      if (DAT_2000db41 != '\0') {
        DAT_2000db41 = '\0';
        DAT_2000d634 = DAT_2000d634 + -1;
        if (DAT_2000d634 == 0) {
          DAT_2000d634 = 500;
          FUN_080169fc(0xfe);
        }
        if ((DAT_2000db42 != 0) &&
           (sVar7 = DAT_2000db42 + -1, bVar1 = DAT_2000db42 == 1, DAT_2000db42 = sVar7, bVar1)) {
          thunk_FUN_080136e8();
          DAT_2000de44 = 0;
          if (DAT_2000d243 == '\0') {
            return;
          }
          FUN_0801176c();
          FUN_08011b10(DAT_2000d2c2);
          return;
        }
      }
      return;
    }
    dVar2 = USART1_SR;
    if (-1 < (int)(dVar2 << 0x18)) {
      if (!bVar1) goto LAB_0801706a;
      DAT_2000da3c = (ushort)uVar4;
      goto LAB_08017066;
    }
    USART1_DR = (uint)(byte)(&DAT_2000da3e)[uVar4];
    bVar1 = true;
    USART1_SR = 0xffffffbf;
    uVar4 = uVar4 + 1 & 0xff;
    sVar7 = 500;
    uVar8 = 1;
  } while( true );
}



// ---- FUN_080170c4 @ 080170c4

void FUN_080170c4(void)

{
  NVIC_ICER1 = 0x20;
  return;
}



// ---- FUN_080170d4 @ 080170d4

void FUN_080170d4(uint param_1)

{
  uint uVar1;
  char cVar2;
  
  if (DAT_2000de58 == '\0') {
    uVar1 = param_1 & ~(uint)DAT_2000de5a;
    cVar2 = '\0';
    if (uVar1 != 0) {
      do {
        cVar2 = cVar2 + '\x01';
        if ((uVar1 & 1) != 0) {
          DAT_2000de58 = cVar2;
          break;
        }
        uVar1 = uVar1 >> 1;
      } while (cVar2 != '\x10');
    }
  }
  DAT_2000de5a = (short)param_1;
  return;
}



// ---- FUN_08017100 @ 08017100

void FUN_08017100(int param_1,int param_2,undefined1 *param_3,byte param_4)

{
  if (param_2 == 0) {
    if (param_1 == 4) {
      DAT_2000de5c = DAT_2000de5c & 0xfe;
      return;
    }
    if (param_1 == 5) {
      DAT_2000de5c = DAT_2000de5c & 0xfd;
      return;
    }
    if (param_1 == 6) {
      param_3 = &DAT_2000de58;
      param_4 = DAT_2000de5c & 0xfb;
    }
    if (param_1 == 6) {
      param_3[4] = param_4;
    }
  }
  else {
    if (param_1 == 4) {
      DAT_2000de5c = DAT_2000de5c | 1;
      return;
    }
    if (param_1 == 5) {
      DAT_2000de5c = DAT_2000de5c | 2;
      return;
    }
    if (param_1 == 6) {
      DAT_2000de5c = DAT_2000de5c | 4;
      return;
    }
  }
  return;
}



// ---- FUN_08017168 @ 08017168

undefined2 FUN_08017168(void)

{
  return 0x108;
}



// ---- FUN_0801717c @ 0801717c

void FUN_0801717c(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  ushort uVar1;
  undefined2 uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  undefined4 local_1c;
  undefined4 uStack_18;
  
  local_1c = param_2;
  uStack_18 = param_3;
  uVar2 = FUN_08017168();
  local_1c = CONCAT22(local_1c._2_2_,uVar2);
  uVar2 = FUN_08001334();
  local_1c = CONCAT22(uVar2,(undefined2)local_1c);
  FUN_080013c8(2,0x24,1);
  uVar5 = 0;
  do {
    uVar1 = *(ushort *)((int)&local_1c + uVar5 * 2);
    FUN_08010658(0,1,uVar5,(int)&uStack_18 + uVar5 * 2,param_1);
    if (uVar1 == 0xffff) {
      uVar6 = 0xff;
      uVar4 = 0xffff;
    }
    else {
      uVar6 = 0;
      if (uVar1 >> 8 != 0) {
        uVar6 = 0x10 >> (uint)(uVar1 >> 8) & 0xff;
      }
      uVar4 = uVar1 & 0xff;
      if ((uVar1 & 0xff) != 0) {
        if (uVar4 < 0x11) {
          uVar4 = 1 << (uVar4 - 1 & 0xff) & 0xffff;
        }
        else if (uVar4 < 0x20) {
          uVar4 = ~((uint)~((1 << (uVar4 - 0x11 & 0xff)) << 0x11) >> 0x11) & 0xffff;
        }
        else if (uVar4 < 0x2e) {
          uVar4 = ~((uint)~((1 << (uVar4 - 0x20 & 0xff)) << 0x12) >> 0x12) & 0xffff;
        }
        else {
          uVar4 = ~((uint)~((1 << (uVar4 - 0x2e & 0xff)) << 0x13) >> 0x13) & 0xffff;
        }
      }
    }
    FUN_080013c8(0,0x27,uVar6 & 1);
    FUN_080013c8(0,0x26,(uVar6 & 0xf) >> 3);
    FUN_08001414(0,0,uVar4);
    FUN_08010730(0,3000);
    while (iVar3 = FUN_08010744(0), iVar3 != 0) {
      FUN_08000be4();
      FUN_08001518(1);
      if ((DAT_2000de5c & 1) != 0) {
        FUN_080013c8(2,0x24,0);
        FUN_08010658(0,1);
        FUN_08010730(0,0x14);
        while (iVar3 = FUN_08010744(0), iVar3 != 0) {
          FUN_08001518(1);
        }
        return;
      }
      FUN_08015bec();
    }
    uVar5 = uVar5 ^ 1;
  } while( true );
}



// ---- FUN_080172ac @ 080172ac

void FUN_080172ac(void)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  undefined4 in_r3;
  int iVar4;
  int extraout_r3;
  uint uVar5;
  uint uVar6;
  
  uVar1 = FUN_08017818();
  iVar2 = FUN_0801786c();
  if (iVar2 == 0) {
    uVar5 = uVar1 & 0x9f;
  }
  else {
    uVar5 = uVar1;
  }
  uVar6 = 0;
  do {
    iVar4 = (int)uVar5 >> (uVar6 & 0xff);
    if (iVar4 << 0x1f < 0) {
      FUN_080013c8(0,uVar6 & 0xff,1,iVar4,in_r3);
      iVar4 = extraout_r3;
    }
    uVar6 = uVar6 + 1;
  } while (uVar6 != 8);
  FUN_080013c8(2,0x24,1,iVar4,in_r3);
  FUN_080013c8(2,0x25,1);
  while( true ) {
    FUN_08000be4();
    FUN_08001518(1);
    if ((DAT_2000de5c & 3) != 0) break;
    uVar6 = (uint)DAT_2000de58;
    if (uVar6 == 0xff) {
      if (DAT_2000de5a == 0) {
        DAT_2000de58 = 0;
      }
    }
    else if (uVar6 != 0) {
      uVar6 = uVar6 - 1;
      if (((int)uVar6 < 8) && ((iVar2 != 0 || ((0x9f >> (uVar6 & 0xff)) << 0x1f < 0)))) {
        uVar5 = (uVar5 ^ 1 << (uVar6 & 0xff)) & 0xffff;
        FUN_080013c8(0,uVar6 & 0xff);
      }
      DAT_2000de58 = 0xff;
    }
    FUN_08015bec(0);
  }
  FUN_080013c8(2,0x24,0);
  FUN_080013c8(2,0x25,0);
  uVar6 = 0;
  do {
    uVar3 = uVar6 & 0xff;
    uVar6 = uVar6 + 1;
    FUN_080013c8(0,uVar3);
  } while (uVar6 != 8);
  if (iVar2 == 0) {
    uVar5 = uVar5 & 0xffff | 0x60;
  }
  if ((DAT_2000de5c == 2) && (uVar5 != uVar1)) {
    FUN_08017824(uVar5);
  }
  FUN_08010730(0,0x14);
  while (iVar2 = FUN_08010744(0), iVar2 != 0) {
    FUN_08001518(1);
  }
  return;
}



// ---- FUN_080173bc @ 080173bc

void FUN_080173bc(void)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  byte bVar5;
  
  iVar2 = FUN_0801786c();
  if (iVar2 != 0) {
    uVar3 = FUN_08017838();
    FUN_080013c8(0,uVar3,1);
    FUN_080013c8(2,0x24,1);
    FUN_080013c8(2,0x25,1);
    uVar4 = uVar3;
    while( true ) {
      FUN_08000be4();
      FUN_08001518(1);
      bVar5 = DAT_2000de5c & 3;
      if ((DAT_2000de5c & 3) != 0) break;
      if (DAT_2000de58 == -1) {
        cVar1 = '\0';
        if (DAT_2000de5a == 0) {
LAB_0801740a:
          DAT_2000de58 = cVar1;
        }
      }
      else if (DAT_2000de58 != '\0') {
        FUN_080013c8(bVar5,uVar4,bVar5);
        uVar4 = (uint)(byte)(DAT_2000de58 - 1);
        FUN_080013c8(bVar5,uVar4,1);
        cVar1 = -1;
        goto LAB_0801740a;
      }
      FUN_08015bec(0);
    }
    FUN_080013c8(2,0x24,0);
    FUN_080013c8(2,0x25,0);
    FUN_080013c8(0,uVar4);
    if ((DAT_2000de5c == 2) && (uVar4 != uVar3)) {
      FUN_08017844(uVar4);
    }
    FUN_08010730(0,0x14);
    while (iVar2 = FUN_08010744(0), iVar2 != 0) {
      FUN_08001518(1);
    }
  }
  return;
}



// ---- thunk_FUN_08017838 @ 08017484

undefined1 thunk_FUN_08017838(void)

{
  return DAT_2000de65;
}



// ---- FUN_08017488 @ 08017488

uint FUN_08017488(uint param_1)

{
  int iVar1;
  
  iVar1 = FUN_08017818();
  return iVar1 >> (param_1 & 0xff) & 1;
}



// ---- FUN_08017498 @ 08017498

bool FUN_08017498(void)

{
  int iVar1;
  bool bVar2;
  
  FUN_080013c8(2,0x24,1);
  FUN_080013c8(2,0x25,1);
  while( true ) {
    FUN_08001518(1);
    if ((DAT_2000de5c & 3) != 0) break;
    FUN_08015bec();
  }
  FUN_080013c8(2,0x24,0);
  FUN_080013c8(2,0x25,0);
  bVar2 = DAT_2000de5c == 2;
  FUN_08010730(0,0x14);
  while (iVar1 = FUN_08010744(0), iVar1 != 0) {
    FUN_08001518(1);
  }
  return bVar2;
}



// ---- FUN_08017504 @ 08017504

void FUN_08017504(void)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  byte bVar4;
  byte bVar5;
  uint uVar6;
  int unaff_r6;
  uint unaff_r7;
  int iVar7;
  undefined2 auStack_2c [4];
  
  FUN_08001414(0,0,8);
  uVar1 = FUN_080132b0();
  uVar6 = 0;
  iVar7 = 0;
  bVar5 = 0;
  while( true ) {
    FUN_08015bec(0);
    FUN_08001518(1);
    FUN_08000be4();
    uVar2 = FUN_08000c4c(0x10);
    bVar4 = DAT_2000de5c & 4;
    if ((DAT_2000de5c & 4) != 0) {
      if ((iVar7 == 2) && (uVar6 < 2)) {
        bVar4 = bVar5;
        if (bVar5 == 0) {
          FUN_080013c8(2,0x26,0);
          FUN_080013c8(0,0x26,1);
          FUN_08010730(0,0x14);
          unaff_r6 = 0x20;
          bVar4 = 1;
          iVar7 = 3;
          unaff_r7 = 0;
        }
      }
      else {
        bVar4 = 1;
      }
    }
    if ((int)((uint)DAT_2000de5c << 0x1f) < 0) goto LAB_08017590;
    if (((int)((uint)DAT_2000de5c << 0x1e) < 0) && (uVar6 == 2)) break;
    bVar5 = bVar4;
    if (uVar6 < 2) {
      if (uVar2 < uVar1) {
        FUN_080013c8(0,0x26);
        FUN_080013c8(2,0x26,0);
        FUN_08010658(0,1);
        iVar7 = 0;
      }
      else if (iVar7 == 1) {
        iVar3 = FUN_08010744(0);
        if (iVar3 == 0) {
          FUN_080013c8(2,0x26,1);
          iVar7 = 2;
        }
      }
      else if (iVar7 == 3) {
        iVar3 = FUN_08010744(0);
        if (iVar3 == 0) {
          unaff_r6 = unaff_r6 + -1;
          unaff_r7 = unaff_r7 + uVar2;
          if (unaff_r6 == 0) {
            auStack_2c[uVar6] = (short)(unaff_r7 >> 5);
            FUN_080013c8(0,0x26,0);
            if (uVar6 == 0) {
              FUN_080013c8(2,0x26,1);
              FUN_08001414(0,0,0x8000);
              uVar6 = 1;
              iVar7 = 2;
              unaff_r6 = 0;
            }
            else {
              FUN_080013c8(2,0x25,1);
              FUN_08010658(0,1,0);
              FUN_08001414(0,0,0xffff);
              uVar6 = 2;
              iVar7 = 4;
            }
          }
          else {
            FUN_08010730(0,0x14);
          }
        }
      }
      else if (iVar7 == 0) {
        FUN_08010658(0,1);
        FUN_08010730(0,500);
        iVar7 = 1;
      }
    }
  }
  FUN_0801787c(auStack_2c);
LAB_08017590:
  FUN_080013c8(2,0x25,0);
  FUN_080013c8(0,0x26);
  FUN_080013c8(2,0x26,0);
  FUN_08010658(0,1);
  FUN_08001414(0,0);
  return;
}



// ---- FUN_080176c0 @ 080176c0

/* WARNING: Removing unreachable block (ram,0x08017700) */
/* WARNING: Removing unreachable block (ram,0x080176ea) */
/* WARNING: Removing unreachable block (ram,0x080176cc) */
/* WARNING: Removing unreachable block (ram,0x080176d4) */
/* WARNING: Removing unreachable block (ram,0x080176f8) */
/* WARNING: Removing unreachable block (ram,0x08017716) */
/* WARNING: Removing unreachable block (ram,0x0801771c) */
/* WARNING: Removing unreachable block (ram,0x0801777a) */
/* WARNING: Removing unreachable block (ram,0x08017782) */
/* WARNING: Removing unreachable block (ram,0x0801777e) */
/* WARNING: Removing unreachable block (ram,0x08017788) */
/* WARNING: Removing unreachable block (ram,0x08017724) */
/* WARNING: Removing unreachable block (ram,0x08017726) */

void FUN_080176c0(void)

{
  int iVar1;
  
  DAT_2000de60 = 0;
  iVar1 = *(int *)(&DAT_0801b6ec + (uint)DAT_2000de61 * 8);
  if (*(undefined **)(&DAT_08003d00 + iVar1) == &DAT_424f4c47) {
    DAT_2000de62 = *(undefined2 *)(&DAT_08003d04 + iVar1);
    DAT_2000de64 = (&DAT_08003d06)[iVar1];
    DAT_2000de65 = (&DAT_08003d07)[iVar1];
    DAT_2000de66 = *(undefined2 *)(&DAT_08003d08 + iVar1);
    DAT_2000de68 = *(undefined2 *)(&DAT_08003d0a + iVar1);
  }
  else {
    DAT_2000de62 = 0x61;
    DAT_2000de64 = 0;
    DAT_2000de65 = 0;
    DAT_2000de68 = 0xffff;
    DAT_2000de66 = 0xffff;
  }
  return;
}



// ---- FUN_080177b8 @ 080177b8

int FUN_080177b8(int param_1)

{
  if ((DAT_2000de60 == '\0') || (0xf < param_1)) {
    return 0;
  }
  return (int)&vec_MemManage + param_1 * 0x300 + *(int *)(&DAT_0801b6ec + (uint)DAT_2000de61 * 8);
}



// ---- FUN_080177e8 @ 080177e8

undefined * FUN_080177e8(int param_1)

{
  if ((DAT_2000de60 == '\0') || (1 < param_1)) {
    return (undefined *)0x0;
  }
  return &UNK_08003100 + param_1 * 0x600 + *(int *)(&DAT_0801b6ec + (uint)DAT_2000de61 * 8);
}



// ---- FUN_08017818 @ 08017818

undefined2 FUN_08017818(void)

{
  return DAT_2000de62;
}



// ---- FUN_08017824 @ 08017824

void FUN_08017824(uint param_1)

{
  if (DAT_2000de62 != param_1) {
    DAT_2000de62 = (ushort)param_1;
    DAT_2000de6a = 1;
  }
  return;
}



// ---- FUN_08017838 @ 08017838

undefined1 FUN_08017838(void)

{
  return DAT_2000de65;
}



// ---- FUN_08017844 @ 08017844

void FUN_08017844(uint param_1)

{
  if (DAT_2000de65 != param_1) {
    DAT_2000de65 = (byte)param_1;
    DAT_2000de6a = 1;
  }
  return;
}



// ---- FUN_08017858 @ 08017858

void FUN_08017858(void)

{
  if (DAT_2000de64 == '\0') {
    DAT_2000de64 = '\x01';
    DAT_2000de6a = 1;
  }
  return;
}



// ---- FUN_0801786c @ 0801786c

bool FUN_0801786c(void)

{
  return DAT_2000de64 != '\0';
}



// ---- FUN_0801787c @ 0801787c

void FUN_0801787c(short *param_1)

{
  if ((DAT_2000de66 != *param_1) || (DAT_2000de68 != param_1[1])) {
    DAT_2000de6a = 1;
    DAT_2000de66 = *param_1;
    DAT_2000de68 = param_1[1];
  }
  return;
}



// ---- FUN_0801789c @ 0801789c

undefined2 FUN_0801789c(int param_1)

{
  undefined2 uVar1;
  
  if (param_1 < 2) {
    uVar1 = (&DAT_2000de66)[param_1];
  }
  else {
    uVar1 = 0xffff;
  }
  return uVar1;
}



// ---- FUN_080178b4 @ 080178b4

undefined1 FUN_080178b4(void)

{
  return DAT_2000de6a;
}



// ---- FUN_080178c0 @ 080178c0

void FUN_080178c0(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 *puVar1;
  
  DAT_2000de6c = param_1;
  if (DAT_2000de60 == '\0') {
    FUN_080004ea(param_1,0x4000,0xff,param_4,param_4);
    puVar1 = DAT_2000de6c;
    *DAT_2000de6c = 0x54445653;
    puVar1[1] = 0x44414548;
    puVar1[0xfff] = 0x544f4f46;
    puVar1[2] = 0;
  }
  else {
    FUN_080004b8(param_1,*(int *)(&DAT_0801b6ec + (uint)DAT_2000de61 * 8) + 0x8000000,0x4000);
    DAT_2000de6c[2] = DAT_2000de6c[2] + 1;
  }
  puVar1 = DAT_2000de6c;
  DAT_2000de6c[0xf40] = &DAT_424f4c47;
  *(undefined2 *)(puVar1 + 0xf41) = DAT_2000de62;
  *(undefined1 *)((int)puVar1 + 0x3d07) = DAT_2000de65;
  *(undefined1 *)((int)puVar1 + 0x3d06) = DAT_2000de64;
  *(undefined2 *)(puVar1 + 0xf42) = DAT_2000de66;
  *(undefined2 *)((int)puVar1 + 0x3d0a) = DAT_2000de68;
  return;
}



// ---- FUN_0801795c @ 0801795c

void FUN_0801795c(int param_1)

{
  if ((DAT_2000de6c == 0) || (0xf < param_1)) {
    return;
  }
  FUN_080004b8(param_1 * 0x300 + DAT_2000de6c + 0x10);
  return;
}



// ---- FUN_0801797c @ 0801797c

void FUN_0801797c(int param_1)

{
  if ((DAT_2000de6c == 0) || (1 < param_1)) {
    return;
  }
  FUN_080004b8(param_1 * 0x600 + DAT_2000de6c + 0x3100);
  return;
}



// ---- FUN_0801799c @ 0801799c

void FUN_0801799c(void)

{
  undefined4 uVar1;
  undefined4 in_r3;
  
  if (DAT_2000de6c == 0) {
    return;
  }
  FUN_0800045c();
  if (DAT_2000de60 == '\0') {
    FUN_08000478(2);
    FUN_08000478(3);
    uVar1 = 0x8000;
  }
  else {
    FUN_08000478(*(undefined4 *)(&DAT_0801b6f0 + (DAT_2000de61 ^ 1) * 8));
    uVar1 = *(undefined4 *)(&DAT_0801b6ec + (DAT_2000de61 ^ 1) * 8);
  }
  FUN_08000486(uVar1,DAT_2000de6c,0x2000,in_r3);
  return;
}



// ---- FUN_080179f4 @ 080179f4

void FUN_080179f4(int *param_1,uint param_2)

{
  short sVar1;
  ushort uVar2;
  byte *pbVar3;
  ushort *puVar4;
  short *psVar5;
  
  *(short *)((int)param_1 + 0x51fa) = *(short *)((int)param_1 + 0x51fa) << (param_2 & 0xff);
  psVar5 = (short *)((int)param_1 + 0x51fe);
  puVar4 = (ushort *)((int)param_1 + 0x51fa);
  while( true ) {
    sVar1 = *psVar5;
    uVar2 = *(ushort *)(param_1 + 0x147f);
    if ((int)param_2 <= (int)sVar1) break;
    param_2 = (uint)(short)((short)param_2 - sVar1);
    *puVar4 = *puVar4 | uVar2 << (param_2 & 0xff);
    uVar2 = 0;
    if (*param_1 != 0) {
      *param_1 = *param_1 + -1;
      pbVar3 = (byte *)param_1[0x1506];
      param_1[0x1506] = (int)(pbVar3 + 1);
      uVar2 = (ushort)*pbVar3;
    }
    *(ushort *)(param_1 + 0x147f) = uVar2;
    *psVar5 = 8;
  }
  sVar1 = sVar1 - (short)param_2;
  *psVar5 = sVar1;
  *puVar4 = *puVar4 | (ushort)((int)(uint)uVar2 >> ((int)sVar1 & 0xffU));
  return;
}



// ---- FUN_08017a6a @ 08017a6a

uint FUN_08017a6a(int param_1,int param_2)

{
  ushort uVar1;
  
  uVar1 = *(ushort *)(param_1 + 0x51fa);
  FUN_080179f4();
  return (int)(uint)uVar1 >> (0x10U - param_2 & 0xff) & 0xffff;
}



// ---- FUN_08017a82 @ 08017a82

undefined4 FUN_08017a82(int param_1,uint param_2,int param_3,uint param_4,int param_5)

{
  short *psVar1;
  byte bVar2;
  undefined4 uVar3;
  ushort uVar4;
  int iVar5;
  ushort *puVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  short asStack_94 [18];
  ushort auStack_70 [18];
  ushort auStack_4c [17];
  short local_2a;
  
  iVar5 = 1;
  do {
    asStack_94[iVar5] = 0;
    iVar5 = iVar5 + 1;
  } while (iVar5 != 0x11);
  uVar4 = 0;
  while( true ) {
    if ((int)param_2 <= (int)(uint)uVar4) break;
    bVar2 = *(byte *)(param_3 + (uint)uVar4);
    asStack_94[bVar2] = asStack_94[bVar2] + 1;
    uVar4 = uVar4 + 1;
  }
  puVar6 = auStack_4c + 1;
  auStack_4c[1] = 0;
  iVar5 = 1;
  do {
    psVar1 = asStack_94 + iVar5;
    uVar4 = *puVar6;
    uVar11 = 0x10 - iVar5;
    iVar5 = iVar5 + 1;
    puVar6 = puVar6 + 1;
    *puVar6 = uVar4 + (*psVar1 << (uVar11 & 0xff));
  } while (iVar5 != 0x11);
  if (local_2a == 0) {
    uVar9 = 0x10 - (param_4 & 0xffff);
    for (uVar11 = 1; (int)uVar11 <= (int)param_4; uVar11 = uVar11 + 1 & 0xffff) {
      auStack_4c[uVar11] = (ushort)((int)(uint)auStack_4c[uVar11] >> (uVar9 & 0xff));
      auStack_70[uVar11] = (ushort)(1 << (param_4 - uVar11 & 0xff));
    }
    for (iVar5 = 0; (uVar11 + iVar5 & 0xffff) < 0x11; iVar5 = iVar5 + 1) {
      auStack_70[uVar11 + iVar5] = (ushort)(1 << ((0x10 - uVar11) - iVar5 & 0xff));
    }
    uVar11 = (int)(uint)auStack_4c[param_4 + 1] >> (uVar9 & 0xff);
    if (uVar11 != 0) {
      for (; uVar11 = uVar11 & 0xffff, uVar11 != (1 << (param_4 & 0xff) & 0xffffU);
          uVar11 = uVar11 + 1) {
        *(undefined2 *)(param_5 + uVar11 * 2) = 0;
      }
    }
    uVar11 = param_2 & 0xffff;
    for (uVar4 = 0; (int)(uint)uVar4 < (int)param_2; uVar4 = uVar4 + 1) {
      bVar2 = *(byte *)(param_3 + (uint)uVar4);
      uVar10 = (uint)bVar2;
      if (bVar2 != 0) {
        uVar8 = (uint)auStack_4c[uVar10];
        uVar12 = auStack_70[uVar10] + uVar8;
        if ((int)param_4 < (int)uVar10) {
          puVar6 = (ushort *)(param_5 + ((int)uVar8 >> (uVar9 & 0xff)) * 2);
          for (uVar7 = (uint)bVar2 - (param_4 & 0xffff); (uVar7 & 0xffff) != 0;
              uVar7 = (uVar7 & 0xffff) - 1) {
            if (*puVar6 == 0) {
              iVar5 = param_1 + uVar11 * 2;
              *(undefined2 *)(iVar5 + 0x200c) = 0;
              *(undefined2 *)(iVar5 + 0x2802) = 0;
              *puVar6 = (ushort)uVar11;
              uVar11 = uVar11 + 1 & 0xffff;
            }
            if ((uVar8 & 1 << (0xf - param_4 & 0xff) & 0xffffU) == 0) {
              iVar5 = *puVar6 + 0x1006;
            }
            else {
              iVar5 = *puVar6 + 0x1401;
            }
            puVar6 = (ushort *)(param_1 + iVar5 * 2);
            uVar8 = (uVar8 & 0x7fff) << 1;
          }
          *puVar6 = uVar4;
        }
        else {
          for (iVar5 = 0; (uVar8 + iVar5 & 0xffff) < (uVar12 & 0xffff); iVar5 = iVar5 + 1) {
            *(ushort *)(param_5 + uVar8 * 2 + iVar5 * 2) = uVar4;
          }
        }
        auStack_4c[uVar10] = (ushort)uVar12;
      }
    }
    uVar3 = 0;
  }
  else {
    uVar3 = 1;
  }
  return uVar3;
}



// ---- FUN_08017c56 @ 08017c56

undefined4 FUN_08017c56(int param_1,int param_2,undefined4 param_3,int param_4)

{
  short sVar1;
  short sVar2;
  undefined2 uVar3;
  undefined4 uVar4;
  int iVar5;
  undefined2 *puVar7;
  undefined2 *puVar6;
  undefined1 *puVar8;
  int iVar9;
  uint uVar10;
  int iVar11;
  ushort uVar12;
  undefined1 *puVar13;
  
  sVar2 = FUN_08017a6a(param_1,param_3,param_3,param_4,param_1,param_2,param_3);
  if (sVar2 == 0) {
    uVar3 = FUN_08017a6a(param_1,param_3);
    puVar13 = (undefined1 *)(param_1 + 0x5402);
    do {
      puVar8 = puVar13 + 1;
      *puVar13 = (char)sVar2;
      puVar13 = puVar8;
    } while (puVar8 != (undefined1 *)(param_1 + (param_2 - 1U & 0xffff) + 0x5403));
    puVar6 = (undefined2 *)(param_1 + 0x4ffa);
    do {
      puVar7 = puVar6 + 1;
      *puVar6 = uVar3;
      puVar6 = puVar7;
    } while (puVar7 != (undefined2 *)(param_1 + 0x51fa));
    return 0;
  }
  iVar11 = 0;
  do {
    puVar13 = (undefined1 *)(param_1 + iVar11 + 0x5401);
    do {
      if (sVar2 <= iVar11) {
        for (; (short)iVar11 < param_2; iVar11 = iVar11 + 1) {
          *(undefined1 *)(param_1 + iVar11 + 0x5402) = 0;
        }
        iVar11 = FUN_08017a82(param_1,param_2,param_1 + 0x5402,8,param_1 + 0x4ffa);
        if (iVar11 == 0) {
          return 0;
        }
        return 1;
      }
      uVar12 = *(ushort *)(param_1 + 0x51fa) >> 0xd;
      if (uVar12 == 7) {
        uVar12 = 7;
        for (uVar10 = 0x1000; (*(ushort *)(param_1 + 0x51fa) & uVar10) != 0; uVar10 = uVar10 >> 1) {
          uVar12 = uVar12 + 1;
        }
        if ((short)uVar12 < 7) goto LAB_08017cb8;
        iVar5 = (int)(short)(uVar12 - 3);
      }
      else {
LAB_08017cb8:
        iVar5 = 3;
      }
      iVar11 = (int)(short)((short)iVar11 + 1);
      uVar4 = FUN_080179f4(param_1,iVar5);
      puVar13 = puVar13 + 1;
      *puVar13 = (char)uVar12;
    } while (param_4 != iVar11);
    iVar5 = FUN_08017a6a(uVar4,2);
    iVar9 = 0;
    while( true ) {
      sVar1 = (short)iVar9;
      iVar9 = iVar9 + 1;
      iVar11 = (int)(short)((short)param_4 + sVar1);
      if ((iVar5 - iVar9) * 0x10000 < 0) break;
      *(undefined1 *)(iVar11 + param_1 + 0x5402) = 0;
    }
  } while( true );
}



// ---- FUN_08017d5e @ 08017d5e

bool FUN_08017d5e(int *param_1,int *param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  
  iVar2 = *param_2;
  if (iVar2 == 0x5a455153) {
    param_1[0x1506] = (int)param_2 + 0xe;
    param_1[1] = param_2[2];
    *param_1 = param_2[1];
    iVar1 = param_2[3];
    *(short *)(param_1 + 0x1480) = (short)iVar1;
    *(undefined2 *)((int)param_1 + 0x5202) = 0;
    *(undefined2 *)((int)param_1 + 0x51fe) = 0;
    *(undefined2 *)(param_1 + 0x147f) = 0;
    *(undefined2 *)((int)param_1 + 0x51fa) = 0;
    iVar1 = FUN_080179f4(param_1,0x10,(short)iVar1,0x51fa,param_4);
    *(undefined2 *)(iVar1 + 0x2008) = 0;
    *(undefined2 *)(iVar1 + 0x2ff8) = 0;
  }
  return iVar2 == 0x5a455153;
}



// ---- FUN_08017dbc @ 08017dbc

undefined4 FUN_08017dbc(int param_1,undefined4 *param_2,undefined2 *param_3)

{
  ushort uVar1;
  short sVar2;
  short sVar3;
  undefined2 uVar4;
  short sVar5;
  undefined4 uVar6;
  byte *pbVar7;
  int iVar8;
  byte *pbVar9;
  ushort *puVar10;
  int iVar11;
  uint uVar12;
  undefined2 *puVar14;
  undefined2 *puVar13;
  uint uVar15;
  undefined1 *puVar16;
  uint uVar17;
  int iVar18;
  uint uVar19;
  byte *pbVar20;
  short *psVar21;
  short *psVar22;
  uint uVar23;
  undefined2 local_3c;
  
  uVar12 = *(uint *)(param_1 + 4);
  if (uVar12 == 0) {
    *param_3 = 0;
    return 1;
  }
  if (0x1fff < uVar12) {
    uVar12 = 0x2000;
  }
  pbVar20 = (byte *)(param_1 + 8);
  local_3c = (undefined2)uVar12;
  uVar23 = uVar12 & 0xffff;
  psVar21 = (short *)(param_1 + 0x2008);
  puVar10 = (ushort *)(param_1 + 0x200a);
  pbVar9 = pbVar20;
  while( true ) {
    sVar5 = *psVar21;
    uVar19 = (int)pbVar9 - ((uint)pbVar20 & 0xffff) & 0xffff;
    *psVar21 = sVar5 + -1;
    if ((short)(sVar5 + -1) < 0) break;
    pbVar7 = pbVar9 + 1;
    *pbVar9 = pbVar20[*puVar10];
    *puVar10 = *puVar10 + 1 & 0x1fff;
    pbVar9 = pbVar7;
    if (((int)pbVar7 - ((uint)pbVar20 & 0xffff) & 0xffff) == uVar23) goto LAB_08017e80;
  }
  psVar22 = (short *)(param_1 + 0x2ff8);
  do {
    while( true ) {
      if (*psVar22 == 0) {
        sVar5 = FUN_08017a6a(param_1,0x10);
        *psVar22 = sVar5;
        iVar11 = FUN_08017c56(param_1,0x13,5,3);
        if (iVar11 != 0) {
          return 0;
        }
        sVar5 = FUN_08017a6a(param_1,9);
        if (sVar5 == 0) {
          uVar4 = FUN_08017a6a(param_1,9);
          puVar16 = (undefined1 *)(param_1 + 0x5203);
          do {
            puVar16 = puVar16 + 1;
            *puVar16 = (char)sVar5;
          } while ((undefined1 *)(param_1 + 0x5401) != puVar16);
          puVar13 = (undefined2 *)(param_1 + 0x2ffa);
          do {
            puVar14 = puVar13 + 1;
            *puVar13 = uVar4;
            puVar13 = puVar14;
          } while ((undefined2 *)(param_1 + 0x4ffa) != puVar14);
        }
        else {
          iVar11 = 0;
          while (iVar11 < sVar5) {
            iVar18 = (int)*(short *)(param_1 + ((*(ushort *)(param_1 + 0x51fa) >> 8) + 0x27fc) * 2 +
                                    2);
            if (0x12 < iVar18) {
              uVar17 = 0x80;
              do {
                if ((*(ushort *)(param_1 + 0x51fa) & uVar17) == 0) {
                  sVar2 = *(short *)(param_1 + (iVar18 + 0x1004) * 2 + 4);
                }
                else {
                  sVar2 = *(short *)(param_1 + (iVar18 + 0x1400) * 2 + 2);
                }
                iVar18 = (int)sVar2;
                uVar17 = uVar17 >> 1;
              } while (0x12 < iVar18);
            }
            uVar6 = FUN_080179f4(param_1,*(undefined1 *)(param_1 + iVar18 + 0x5402));
            sVar2 = (short)iVar11;
            if (iVar18 < 3) {
              if (iVar18 == 0) {
                iVar18 = 1;
              }
              else {
                if (iVar18 == 1) {
                  sVar3 = FUN_08017a6a(uVar6,4);
                  sVar3 = sVar3 + 3;
                }
                else {
                  sVar3 = FUN_08017a6a(uVar6,9);
                  sVar3 = sVar3 + 0x14;
                }
                iVar18 = (int)sVar3;
              }
              iVar8 = 0;
              while( true ) {
                sVar3 = (short)iVar8;
                iVar8 = iVar8 + 1;
                iVar11 = (int)(short)(sVar2 + sVar3);
                if ((iVar18 - iVar8) * 0x10000 < 0) break;
                *(undefined1 *)(iVar11 + param_1 + 0x5204) = 0;
              }
            }
            else {
              iVar8 = param_1 + iVar11;
              iVar11 = (int)(short)(sVar2 + 1);
              *(char *)(iVar8 + 0x5204) = (char)iVar18 + -2;
            }
          }
          for (; (short)iVar11 < 0x1fe; iVar11 = iVar11 + 1) {
            *(undefined1 *)(param_1 + iVar11 + 0x5204) = 0;
          }
          iVar11 = FUN_08017a82(param_1,0x1fe,param_1 + 0x5204,0xc,param_1 + 0x2ffa);
          if (iVar11 != 0) {
            return 0;
          }
        }
        iVar11 = FUN_08017c56(param_1,0xe,4,0xffffffff);
        if (iVar11 != 0) {
          return 0;
        }
      }
      *psVar22 = *psVar22 + -1;
      uVar17 = (uint)*(ushort *)(param_1 + ((*(ushort *)(param_1 + 0x51fa) >> 4) + 0x17fc) * 2 + 2);
      if (0x1fd < uVar17) {
        uVar15 = 8;
        do {
          if ((*(ushort *)(param_1 + 0x51fa) & uVar15) == 0) {
            uVar1 = *(ushort *)(param_1 + (uVar17 + 0x1004) * 2 + 4);
          }
          else {
            uVar1 = *(ushort *)(param_1 + (uVar17 + 0x1400) * 2 + 2);
          }
          uVar17 = (uint)uVar1;
          uVar15 = uVar15 >> 1;
        } while (0x1fd < uVar17);
      }
      FUN_080179f4(param_1,*(undefined1 *)(param_1 + uVar17 + 0x5204));
      if (uVar17 < 0x100) break;
      *psVar21 = (short)uVar17 + -0xfd;
      uVar17 = (uint)*(ushort *)(param_1 + ((*(ushort *)(param_1 + 0x51fa) >> 8) + 0x27fc) * 2 + 2);
      if (0xd < uVar17) {
        uVar15 = 0x80;
        do {
          if ((*(ushort *)(param_1 + 0x51fa) & uVar15) == 0) {
            uVar1 = *(ushort *)(param_1 + (uVar17 + 0x1004) * 2 + 4);
          }
          else {
            uVar1 = *(ushort *)(param_1 + (uVar17 + 0x1400) * 2 + 2);
          }
          uVar17 = (uint)uVar1;
          uVar15 = uVar15 >> 1;
        } while (0xd < uVar17);
      }
      uVar6 = FUN_080179f4(param_1,*(undefined1 *)(param_1 + uVar17 + 0x5402));
      sVar5 = 0;
      if (uVar17 != 0) {
        sVar5 = FUN_08017a6a(uVar6,(int)(short)(uVar17 - 1));
        sVar5 = (short)(1 << (uVar17 - 1 & 0xff)) + sVar5;
      }
      *(ushort *)(param_1 + 0x200a) = ((short)uVar19 + -1) - sVar5 & 0x1fff;
      puVar10 = (ushort *)(param_1 + 0x200a);
      while (sVar5 = *psVar21, *psVar21 = sVar5 + -1, -1 < (short)(sVar5 + -1)) {
        pbVar20[uVar19] = pbVar20[*puVar10];
        uVar19 = uVar19 + 1 & 0xffff;
        *puVar10 = *puVar10 + 1 & 0x1fff;
        if (uVar23 == uVar19) goto LAB_08017e80;
      }
    }
    pbVar20[uVar19] = (byte)uVar17;
    uVar19 = uVar19 + 1 & 0xffff;
  } while (uVar23 != uVar19);
LAB_08017e80:
  uVar19 = (uint)*(short *)(param_1 + 0x5202);
  for (pbVar9 = pbVar20; pbVar9 != pbVar20 + uVar12; pbVar9 = pbVar9 + 1) {
    uVar19 = (uVar19 & 0xffff) >> 8 ^
             (int)*(short *)(&DAT_0801b6fc + ((*pbVar9 ^ uVar19) & 0xff) * 2);
  }
  *(short *)(param_1 + 0x5202) = (short)uVar19;
  iVar11 = *(int *)(param_1 + 4) - uVar12;
  *(int *)(param_1 + 4) = iVar11;
  if (iVar11 == 0) {
    if ((int)*(short *)(param_1 + 0x5200) != uVar19) {
      return 0;
    }
    puVar16 = (undefined1 *)(uVar12 + 7 + param_1);
    while ((undefined1 *)(param_1 + 7 + uVar12 + (0x2000 - uVar23 & 0xffff)) != puVar16) {
      puVar16 = puVar16 + 1;
      *puVar16 = 0xff;
    }
  }
  *param_2 = pbVar20;
  *param_3 = local_3c;
  return 1;
}



// ---- FUN_08018120 @ 08018120

uint FUN_08018120(void)

{
  uint uVar1;
  undefined **ppuVar2;
  uint uVar3;
  
  ppuVar2 = &PTR_FUN_0801882c_1_0801ba9c;
  if (DAT_2000de70 == '\x01') {
    uVar3 = 5;
  }
  else {
    uVar3 = 6;
    ppuVar2 = &PTR_FUN_0801882c_1_0801bab0;
  }
  do {
    while( true ) {
      if (DAT_2000de71 == 0) {
        DAT_2000de71 = 1;
      }
      if (uVar3 < DAT_2000de71) {
        DAT_2000de71 = DAT_2000de71 - 1;
        return 0;
      }
      uVar1 = (*(code *)ppuVar2[DAT_2000de71 + 0x3fffffff])();
      if (uVar1 < 0x18) break;
LAB_08018178:
      if (uVar1 != 0x16) {
        return uVar1;
      }
LAB_0801817c:
      DAT_2000de71 = DAT_2000de71 - 1;
    }
    if (-1 < (int)((0x850001U >> (uVar1 & 0xff)) << 0x1f)) {
      if (uVar1 != 0x11) goto LAB_08018178;
      goto LAB_0801817c;
    }
    DAT_2000de71 = DAT_2000de71 + 1;
  } while( true );
}



// ---- FUN_08018190 @ 08018190

void FUN_08018190(int param_1,undefined4 param_2)

{
  undefined4 uVar1;
  
  uVar1 = FUN_08010758();
  *(undefined4 *)(&DAT_2000de74 + param_1 * 4) = uVar1;
  *(undefined4 *)(&DAT_2000de80 + param_1 * 4) = param_2;
  return;
}



// ---- FUN_080181ac @ 080181ac

void FUN_080181ac(uint param_1)

{
  FUN_080104a4(0,param_1 & 1);
  FUN_080104a4(1,(param_1 & 3) >> 1);
  FUN_080104a4(2,(param_1 & 7) >> 2);
  FUN_080104a4(3,(param_1 & 0xf) >> 3);
  return;
}



// ---- FUN_080181dc @ 080181dc

void FUN_080181dc(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  FUN_08001414(2,0,param_1);
  FUN_08001414(0,0,0,param_4);
  return;
}



// ---- FUN_080181f6 @ 080181f6

void FUN_080181f6(void)

{
  undefined4 in_r3;
  uint uVar1;
  uint uVar2;
  
  if (DAT_2000de8c < 0x16) {
    uVar2 = (uint)(byte)(&DAT_0801bac8)[DAT_2000de8c];
  }
  else {
    uVar2 = 0x3f;
  }
  if (DAT_2000de71 < 0x25) {
    uVar1 = (uint)(byte)(&DAT_0801bade)[DAT_2000de71];
  }
  else {
    uVar1 = 0xff;
  }
  FUN_08001414(2,0);
  FUN_08001414(0,0,uVar1 + uVar2 * 0x100,in_r3);
  return;
}



// ---- FUN_08018244 @ 08018244

void FUN_08018244(void)

{
  uint uVar1;
  int iVar2;
  
  iVar2 = 0;
  do {
    uVar1 = FUN_08000c4c(iVar2);
    (&DAT_2000de8e)[iVar2] = (short)(uVar1 >> 2);
    iVar2 = iVar2 + 1;
  } while (iVar2 != 0x12);
  return;
}



// ---- FUN_08018264 @ 08018264

void FUN_08018264(void)

{
  while ((DAT_2000deb4 & 0xff0000) != 0) {
    FUN_08001518(2);
  }
  return;
}



// ---- FUN_08018280 @ 08018280

void FUN_08018280(void)

{
  undefined4 in_r3;
  
  FUN_080013c8(0,0x24);
  FUN_080013c8(0,0x25);
  FUN_080013c8(0,0x24,1,in_r3);
  return;
}



// ---- FUN_080182a4 @ 080182a4

void FUN_080182a4(void)

{
  int iVar1;
  
  do {
    FUN_08000eac();
    iVar1 = FUN_08001158(2);
  } while (iVar1 == 1);
  return;
}



// ---- FUN_080182b6 @ 080182b6

void FUN_080182b6(undefined1 *param_1)

{
  undefined4 uVar1;
  
  uVar1 = 0xffff;
  if (param_1[2] == '\x01') {
    uVar1 = 0x8000;
  }
  switch(*param_1) {
  case 0:
    FUN_08010110(0);
    FUN_08010118(0x5555555);
    break;
  case 1:
    FUN_08010110(0,uVar1);
    FUN_08010118(0x5555555);
    break;
  case 2:
    FUN_08010110(uVar1,0);
    FUN_08010118(0x5555555);
    break;
  default:
    FUN_08010110(uVar1,uVar1);
    FUN_08010118(0x5555555);
    break;
  case 4:
    FUN_08010110(0,uVar1);
    FUN_08010118(0x1b4e81);
    break;
  case 5:
    FUN_08010110(uVar1,0);
    FUN_08010118(0x1b4e81);
    break;
  case 6:
    FUN_08010110(uVar1,uVar1);
    FUN_08010118(0x1b4e81);
    break;
  case 7:
    FUN_08010110(0,uVar1);
    FUN_08010118(0x35555552);
    break;
  case 8:
    FUN_08010110(uVar1,0);
    FUN_08010118(0x35555552);
    break;
  case 9:
    FUN_08010110(uVar1,uVar1);
    FUN_08010118(0x35555552);
    break;
  case 10:
    FUN_08010110(0,uVar1);
    FUN_08010118(0x6aaaaaa4);
    break;
  case 0xb:
    FUN_08010110(uVar1,0);
    FUN_08010118(0x6aaaaaa4);
    break;
  case 0xc:
    FUN_08010110(uVar1,uVar1);
    FUN_08010118(0x6aaaaaa4);
    break;
  case 0xd:
    FUN_08010118(0);
    FUN_08016652(0);
  }
  FUN_080181ac(param_1[1]);
  return;
}



// ---- FUN_080183c4 @ 080183c4

void FUN_080183c4(int param_1)

{
  uint uVar1;
  int iVar2;
  
  iVar2 = 0;
  do {
    uVar1 = (uint)*(ushort *)(param_1 + iVar2 * 2);
    switch(iVar2) {
    case 0:
      if (*(ushort *)(param_1 + 2) < 0x400) {
        FUN_08010764(0);
      }
      break;
    case 1:
      if (uVar1 < 0x400) {
        FUN_08010764(1);
      }
      else {
        FUN_08015838(0,(uVar1 & 0xff) << 8);
      }
      break;
    case 2:
      if (*(ushort *)(param_1 + 6) < 0x400) {
        FUN_08010764(2);
      }
      break;
    case 3:
      if (uVar1 < 0x400) {
        FUN_08010764(3);
      }
      else {
        FUN_08015838(1,(uVar1 & 0xff) << 8);
      }
      break;
    default:
      FUN_08010764(iVar2);
    }
    iVar2 = iVar2 + 1;
  } while (iVar2 != 0xf);
  return;
}



// ---- FUN_08018478 @ 08018478

void FUN_08018478(int param_1)

{
  undefined1 uVar1;
  int iVar2;
  int iVar3;
  
  if (param_1 == 0) {
    iVar3 = 0;
    do {
      FUN_08010658(2,iVar3,0);
      iVar2 = iVar3 + 1;
      FUN_08010658(0,iVar3);
      iVar3 = iVar2;
    } while (iVar2 != 3);
    FUN_080181dc(0);
    iVar3 = 0;
    do {
      uVar1 = (&DAT_0801bb03)[iVar3];
      FUN_080013c8(2,uVar1,0);
      iVar3 = iVar3 + 1;
      FUN_080013c8(0,uVar1);
    } while (iVar3 != 4);
  }
  else {
    iVar3 = 0;
    do {
      FUN_08010658(2,iVar3,0);
      iVar2 = iVar3 + 1;
      FUN_08010658(0,iVar3,1);
      iVar3 = iVar2;
    } while (iVar2 != 3);
    FUN_08001414(2,0);
    FUN_08001414(0,0,0xffff);
    iVar3 = 0;
    do {
      uVar1 = (&DAT_0801bb03)[iVar3];
      FUN_080013c8(2,uVar1,0);
      iVar3 = iVar3 + 1;
      FUN_080013c8(0,uVar1,1);
    } while (iVar3 != 4);
  }
  return;
}



// ---- FUN_08018518 @ 08018518

void FUN_08018518(void)

{
  FUN_08018478(0);
  DAT_2000dec4 = 0;
  DAT_2000deba = 0;
  DAT_2000debc = 0;
  DAT_2000debe = 0;
  DAT_2000dec0 = 0;
  FUN_080181f6();
  return;
}



// ---- FUN_08018544 @ 08018544

void FUN_08018544(int param_1)

{
  FUN_080013c8(0,0x26);
  FUN_080013c8(0,0x27);
  if (param_1 << 0x1e < 0) {
    FUN_080013c8(0,0x26,1);
  }
  if (param_1 << 0x1f < 0) {
    FUN_080013c8(0,0x27,1);
    return;
  }
  return;
}



// ---- FUN_0801857e @ 0801857e

bool FUN_0801857e(int param_1)

{
  int iVar1;
  
  iVar1 = FUN_08010758();
  return *(uint *)(&DAT_2000de80 + param_1 * 4) <=
         (uint)(iVar1 - *(int *)(&DAT_2000de74 + param_1 * 4));
}



// ---- FUN_080185a0 @ 080185a0

void FUN_080185a0(void)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  
  if (DAT_2000dec5 == '\x0f') {
    bVar1 = false;
    if (DAT_2000de71 != '\0') {
      bVar1 = true;
    }
  }
  else {
    bVar1 = false;
  }
  iVar2 = FUN_08000c64(2);
  if (DAT_2000dec6 < 3) {
    uVar3 = FUN_08010758();
    if (0xf9 < uVar3) {
      DAT_2000dec6 = DAT_2000dec6 | 1;
    }
    if (iVar2 == 0) {
      DAT_2000dec6 = DAT_2000dec6 | 2;
    }
    if (DAT_2000dec6 < 3) goto LAB_08018630;
  }
  if (iVar2 == 0) {
    if (DAT_2000dec6 < 5) {
      DAT_2000dec6 = 3;
      if (bVar1) {
        FUN_080181dc(0x80);
      }
    }
    else if (DAT_2000dec6 == 5) {
      DAT_2000dec6 = 6;
      FUN_08018190(1,100);
    }
    goto LAB_08018630;
  }
  if (DAT_2000dec6 == 3) {
    FUN_08018190(1,400);
    DAT_2000dec6 = 4;
    if (bVar1) {
      FUN_080181dc(0xf0);
      goto LAB_0801860c;
    }
  }
  else {
LAB_0801860c:
    if (DAT_2000dec6 != 4) goto LAB_08018630;
  }
  iVar2 = FUN_0801857e(1);
  if (iVar2 != 0) {
    if (bVar1) {
      FUN_080181dc(0xff);
    }
    DAT_42400290 = 0;
    DAT_2000dec6 = 5;
  }
LAB_08018630:
  FUN_08000be4();
  FUN_08000eac();
  FUN_080155e8();
  if (DAT_2000dec7 == '\0') {
    FUN_08001518(2);
  }
  if (DAT_2000dec7 != '\0') {
    DAT_2000dec7 = '\0';
  }
  return;
}



// ---- FUN_08018778 @ 08018778

uint FUN_08018778(void)

{
  byte bVar1;
  uint uVar2;
  
  while( true ) {
    if (DAT_2000de71 == 0) {
      DAT_2000de71 = 1;
    }
    bVar1 = DAT_2000de71 - 1;
    if (6 < DAT_2000de71) break;
    FUN_08018518();
    FUN_080182b6(&DAT_0801bb07 + (short)(ushort)bVar1 * 4);
    FUN_080183c4(&DAT_0801bb20 + (short)(ushort)bVar1 * 0x1e);
    if ((&DAT_0801bb0a)[(uint)bVar1 * 4] == '\0') {
      DAT_424102a8 = 1;
    }
    do {
      uVar2 = FUN_080185a0();
    } while (uVar2 == 0);
    DAT_424102a8 = 0;
    if (((uVar2 & 0xfffffffd) == 0x10) || (uVar2 == 0x17)) {
      DAT_2000de71 = DAT_2000de71 + 1;
    }
    else {
      if ((uVar2 != 0x11) && (uVar2 != 0x16)) goto LAB_080187a0;
      DAT_2000de71 = DAT_2000de71 - 1;
    }
  }
  uVar2 = 0;
  DAT_2000de71 = bVar1;
LAB_080187a0:
  FUN_08010118(0);
  return uVar2;
}



// ---- FUN_0801882c @ 0801882c

int FUN_0801882c(void)

{
  int iVar1;
  
  FUN_08018478(1);
  do {
    iVar1 = FUN_080185a0();
  } while (iVar1 == 0);
  FUN_08018478(0);
  return iVar1;
}



// ---- FUN_08018848 @ 08018848

int FUN_08018848(void)

{
  byte bVar1;
  short sVar2;
  bool bVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  int iVar9;
  uint uVar10;
  uint uVar11;
  ushort uVar12;
  uint uVar13;
  uint local_38;
  
  uVar7 = (uint)DAT_2000de71;
  if (uVar7 != 0) {
    uVar7 = uVar7 - 1;
  }
  FUN_08018478(0);
  local_38 = (uint)(byte)(&DAT_0801bbd4)[uVar7 * 2];
  do {
    FUN_08018244();
    bVar1 = (&DAT_0801bbd4)[uVar7 * 2];
    uVar8 = (uint)bVar1;
    if ((&DAT_0801bbd5)[uVar7 * 2] != -1) {
      FUN_08010658(0,(&DAT_0801bbd5)[uVar7 * 2],1);
    }
    FUN_08001414(2,0,0x4000);
    iVar9 = 0;
    do {
      iVar4 = FUN_080185a0();
      if (iVar4 != 0) {
        return iVar4;
      }
      uVar5 = FUN_08000c4c(uVar8);
      uVar11 = 1;
      uVar10 = (uVar5 & 0x3ffff) >> 2;
      bVar3 = false;
      uVar5 = 0;
      do {
        uVar13 = uVar11 & 0xff;
        uVar6 = uVar13 - 2 & 0xff;
        if (((uVar6 < 0xe) && ((int)((0x3f55U >> uVar6) << 0x1f) < 0)) && (uVar8 != uVar13)) {
          if (local_38 == uVar13) {
            uVar6 = FUN_08000c4c(uVar11);
            (&DAT_2000de8e)[uVar11] = (short)(uVar6 >> 2);
          }
          else {
            uVar6 = FUN_08000c4c(uVar11);
            uVar12 = (&DAT_2000de8e)[uVar11];
            uVar6 = (uVar6 & 0x3ffff) >> 2;
            sVar2 = (short)uVar6;
            if (uVar6 < uVar12) {
              uVar12 = uVar12 - sVar2;
            }
            else {
              uVar12 = sVar2 - uVar12;
            }
            if (2 < uVar12) {
              bVar3 = true;
              uVar5 = 1 << (uVar11 & 0xff) & 0xffffU | uVar5;
            }
          }
        }
        uVar11 = uVar11 + 1;
      } while (uVar11 != 0x10);
      if (bVar3) {
        DAT_2000debc = (ushort)bVar1;
        DAT_2000debe = (short)uVar5;
        DAT_2000dec0 = 1;
        return 1;
      }
      if (uVar10 < 0x21) {
        uVar5 = 0;
      }
      else if (uVar10 < 0x3d0) {
        uVar5 = (int)((uVar10 - 1) * 0xf) / 0x3d0 + 1U & 0xff;
      }
      else {
        uVar5 = 0x10;
      }
      if ((ushort)(&DAT_2000de8e)[uVar8] != uVar10) {
        FUN_08001414(0,0,0xffff >> (0x10 - uVar5 & 0xff) & 0xffff);
      }
      switch(iVar9) {
      case 0:
        if (uVar10 < 0x3d0) {
          FUN_08001414(2,0,0x8000);
          iVar9 = 1;
        }
        break;
      case 1:
        if (0x3cf < uVar10) {
          FUN_08001414(2,0,1);
          iVar9 = 2;
          local_38 = uVar8;
        }
        break;
      case 2:
        if ((uVar10 < (ushort)(&DAT_2000de8e)[uVar8]) && (uVar10 < 0x3d0)) {
          iVar9 = 3;
        }
        break;
      case 3:
        uVar5 = (uint)(ushort)(&DAT_2000de8e)[uVar8];
        if (uVar5 < uVar10) {
          if (0x10 < (int)(uVar10 - uVar5)) {
            DAT_2000debe = 1;
LAB_080189ee:
            DAT_2000debc = bVar1 + 0x80;
            DAT_2000dec0 = 0;
            return 1;
          }
        }
        else if (0xbf < (int)(uVar5 - uVar10)) {
          DAT_2000debe = 2;
          goto LAB_080189ee;
        }
      }
      (&DAT_2000de8e)[uVar8] = (short)uVar10;
    } while ((iVar9 != 3) || (0x20 < uVar10));
    FUN_08018190(0,0xfa);
    do {
      iVar9 = FUN_0801857e(0);
    } while (iVar9 == 0);
    uVar7 = uVar7 + 1;
    DAT_2000de71 = DAT_2000de71 + 1;
    FUN_08018518();
    if (uVar7 == 0xb) {
      return 0;
    }
    FUN_08001414(2,0);
    FUN_08018478(0);
  } while( true );
}



// ---- FUN_08018af0 @ 08018af0

uint FUN_08018af0(void)

{
  int iVar1;
  byte bVar2;
  uint uVar3;
  uint uVar4;
  
LAB_08018afa:
  if (DAT_2000de71 == 0) {
    DAT_2000de71 = 1;
  }
  bVar2 = DAT_2000de71 - 1;
  if (9 < DAT_2000de71) {
    uVar3 = 0;
    DAT_2000de71 = bVar2;
LAB_08018b10:
    FUN_08010118(0);
    return uVar3;
  }
  FUN_08018518();
  FUN_08001414(2,0);
  FUN_08001414(0,0,1 << (uint)bVar2 & 0xffff);
  FUN_080182b6(&DAT_0801bbea + (short)(ushort)bVar2 * 4);
  FUN_080183c4(&DAT_0801bc0e + (short)(ushort)bVar2 * 0x1e);
  if ((&DAT_0801bbed)[(uint)bVar2 * 4] == '\0') {
    DAT_424102a8 = 1;
  }
  uVar4 = (uint)(ushort)DAT_2000deb4;
  do {
    do {
      FUN_08018190(0,5);
      do {
        uVar3 = FUN_080185a0();
        if (uVar3 != 0) {
          DAT_424102a8 = 0;
          if (((uVar3 & 0xfffffffd) == 0x10) || (uVar3 == 0x17)) {
            DAT_2000de71 = DAT_2000de71 + 1;
            goto LAB_08018afa;
          }
          if ((uVar3 != 0x11) && (uVar3 != 0x16)) goto LAB_08018b10;
          DAT_2000de71 = DAT_2000de71 - 1;
          goto LAB_08018afa;
        }
        iVar1 = FUN_0801857e();
      } while (iVar1 == 0);
      uVar3 = (uint)(ushort)DAT_2000deb4;
    } while (uVar3 == uVar4);
    bVar2 = 0;
    do {
      if (((int)(uVar3 & ~uVar4) >> (uint)bVar2) << 0x1f < 0) {
        bVar2 = bVar2 + 1;
        if ((bVar2 < 10) && (DAT_2000de71 != bVar2)) {
          DAT_424102a8 = 0;
          DAT_2000de71 = bVar2;
          goto LAB_08018afa;
        }
      }
      bVar2 = bVar2 + 1;
    } while (bVar2 < 0x10);
    uVar4 = uVar3;
  } while( true );
}



// ---- FUN_08018d24 @ 08018d24

int FUN_08018d24(void)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  
  FUN_08018518();
  FUN_08018264();
  uVar3 = 0;
  do {
    uVar6 = 1 << (uVar3 & 0xff);
    if (uVar3 == 0) {
      uVar5 = 0;
LAB_08018d52:
      uVar4 = 1 << (uVar3 + 1 & 0xff);
    }
    else {
      uVar5 = 1 << (uVar3 - 1 & 0xff);
      if ((uVar3 & 0xff) != 0xf) goto LAB_08018d52;
      uVar4 = 0;
    }
    FUN_08001414(0,0,1 << (uVar3 & 0xff) & 0xffff);
    if (uVar3 == 0) {
      FUN_08001414(2,0,1);
    }
    else {
      FUN_08001414(2,0);
    }
    iVar7 = 0;
    do {
      while( true ) {
        while( true ) {
          iVar1 = FUN_080185a0();
          if ((iVar1 != 0) && (2 < iVar1 - 0x10U)) {
            return iVar1;
          }
          if ((DAT_2000deb4 & uVar6) == 0) {
            uVar2 = uVar4;
            if ((uVar3 == 0) && (iVar7 == 0)) {
              uVar2 = 0;
            }
            uVar2 = uVar2 | uVar6;
          }
          else {
            uVar2 = uVar4;
            if ((uVar3 == 0) && (iVar7 == 0)) {
              uVar2 = 0;
            }
            uVar2 = uVar6 | uVar5 | uVar2;
          }
          if ((DAT_2000deb4 & ~uVar2) != 0) {
            uVar6 = 0;
            goto LAB_08018dae;
          }
          if (iVar7 != 0) break;
          if (DAT_2000deb4 == uVar6) {
            FUN_08018190(0,5);
            iVar7 = 1;
          }
        }
        if (iVar7 != 1) break;
        iVar1 = FUN_0801857e();
        if (iVar1 != 0) {
          iVar7 = 2;
        }
      }
    } while (((uVar6 | uVar5) & DAT_2000deb4) != 0);
    uVar3 = uVar3 + 1;
    if (uVar3 == 0x10) {
      return 0;
    }
  } while( true );
  while (uVar6 = uVar6 + 1, uVar6 != 0x1f) {
LAB_08018dae:
    if ((int)(((DAT_2000deb4 & ~uVar2) >> (uVar6 & 0xff)) << 0x1f) < 0) break;
  }
  DAT_2000dec0 = 0;
  DAT_2000debe = (short)uVar6;
  DAT_2000debc = (short)(uVar3 & 0xff);
  return 1;
}



// ---- FUN_08018e38 @ 08018e38

int FUN_08018e38(undefined4 param_1,uint param_2,undefined4 param_3)

{
  undefined1 uVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  
  FUN_08018518();
  FUN_08018264();
  iVar3 = 0;
  do {
    FUN_080181f6();
    uVar1 = (&DAT_0801bd22)[iVar3];
    uVar4 = (byte)(&DAT_0801bd23)[iVar3] + 0x10;
    uVar5 = 1 << (uVar4 & 0xff);
    FUN_080013c8(0,uVar1,1,&DAT_0801bd22 + iVar3,param_1,param_2,param_3);
    param_2 = ~uVar5;
    iVar6 = 0;
    do {
      while( true ) {
        while( true ) {
          iVar2 = FUN_080185a0();
          if ((iVar2 != 0) && (2 < iVar2 - 0x10U)) goto LAB_08018eb2;
          if ((param_2 & DAT_2000deb4) != 0) {
            DAT_2000debc = (undefined2)uVar4;
            uVar5 = 0;
            goto LAB_08018e94;
          }
          if (iVar6 != 0) break;
          if ((DAT_2000deb4 & uVar5) != 0) {
            FUN_08018190(0,5);
            FUN_080013c8(0,uVar1,0);
            iVar6 = 1;
          }
        }
        if (iVar6 != 1) break;
        iVar2 = FUN_0801857e();
        if (iVar2 != 0) {
          iVar6 = 2;
        }
      }
    } while (DAT_2000deb4 != 0);
    iVar3 = iVar3 + 2;
  } while (iVar3 != 8);
  iVar2 = 0;
  goto LAB_08018eb2;
  while (uVar5 = uVar5 + 1, uVar5 != 0x1f) {
LAB_08018e94:
    if ((uVar4 != uVar5) && ((int)((DAT_2000deb4 >> (uVar5 & 0xff)) << 0x1f) < 0)) break;
  }
  DAT_2000debe = (undefined2)uVar5;
  DAT_2000dec0 = 0;
  iVar2 = 1;
LAB_08018eb2:
  FUN_080013c8(0,uVar1);
  return iVar2;
}



// ---- FUN_08018f58 @ 08018f58

int FUN_08018f58(void)

{
  int iVar1;
  
  iVar1 = FUN_080182a4();
  if (iVar1 == 2) {
LAB_08018fa0:
    iVar1 = 2;
  }
  else {
    do {
      DAT_2000decc = 8;
      FUN_08000d30(2,8,&DAT_2000decc,1);
      iVar1 = FUN_080182a4();
      if (iVar1 == 2) goto LAB_08018fa0;
      FUN_08000db8(2,8,&DAT_2000decc);
      iVar1 = FUN_080182a4();
      if (iVar1 == 2) goto LAB_08018fa0;
    } while ((int)((uint)DAT_2000decd << 0x1f) < 0);
  }
  return iVar1;
}



// ---- FUN_08018fac @ 08018fac

undefined4 FUN_08018fac(int param_1,char param_2)

{
  byte bVar1;
  int iVar2;
  undefined4 uVar3;
  
  if ((param_1 != 0) && (iVar2 = FUN_08018f58(), iVar2 != 2)) {
    bVar1 = (byte)(param_1 << 1) | 1;
    DAT_2000decc = '\b';
    DAT_2000decd = bVar1;
    FUN_08000d30(2,8,&DAT_2000decc);
    iVar2 = FUN_08018f58();
    if (iVar2 != 2) {
      DAT_2000decc = '\b';
      DAT_2000decd = bVar1;
      FUN_08000d30(2,8,&DAT_2000decc);
      iVar2 = FUN_08018f58();
      if (iVar2 != 2) {
        DAT_2000decc = param_2 + '\x0e';
        FUN_08000d30(2,8,&DAT_2000decc,1);
        iVar2 = FUN_080182a4();
        if (iVar2 != 2) {
          FUN_08000db8(2,8,&DAT_2000decc,3);
          iVar2 = FUN_080182a4();
          if (iVar2 != 2) {
            DAT_2000decc = 9;
            DAT_2000decf = 8;
            DAT_2000ded0 = 2;
            FUN_08000d30(2,8,&DAT_2000decf,2);
            FUN_080182a4();
            DAT_2000decf = 0;
            FUN_08000d30(2,8,&DAT_2000decf,1);
            uVar3 = FUN_080182a4();
            return uVar3;
          }
        }
      }
    }
  }
  return 2;
}



// ---- FUN_08019080 @ 08019080

int FUN_08019080(void)

{
  int iVar1;
  uint uVar2;
  ushort uVar3;
  uint uVar4;
  
  FUN_08018518();
  iVar1 = FUN_08018fac(3,0);
  if (iVar1 == 0) {
    uVar4 = (uint)DAT_2000dece;
    FUN_080013c8(0,0,1);
    FUN_08018544(0);
    FUN_08018280();
    uVar3 = 4;
    uVar2 = 0;
    while( true ) {
      do {
        iVar1 = FUN_080185a0();
        if (iVar1 != 0) {
          if ((iVar1 == 0x11) || (iVar1 == 0x16)) {
            if (uVar3 == 7) {
              uVar3 = 4;
            }
            else {
              uVar3 = uVar3 + 1 & 0xff;
            }
            FUN_08018544(uVar3 - 4 & 0xff);
          }
          else {
            if ((iVar1 != 0x12) && (iVar1 != 0x17)) {
              return iVar1;
            }
            uVar2 = uVar2 + 1 & 0xff;
            if (uVar4 == uVar2) {
              uVar2 = 0;
            }
            FUN_08001414(0,0,(uVar2 & 0xf) << 0xc);
            FUN_08018280();
          }
        }
        iVar1 = FUN_0801857e(0);
      } while (iVar1 == 0);
      FUN_08018190(0,200);
      iVar1 = FUN_08018fac(uVar3,(uVar2 & 0x7f) << 1);
      if (iVar1 != 0) break;
      if (DAT_2000decc == '\t') {
        FUN_08001414(0,0,CONCAT11(DAT_2000decd,DAT_2000dece) & 0xfff | (uVar2 & 0xf) << 0xc);
        FUN_08001414(2,0,0);
      }
    }
    DAT_2000debe = (undefined2)uVar2;
    DAT_2000dec0 = 0;
    DAT_2000debc = uVar3;
  }
  return 1;
}



// ---- FUN_08019164 @ 08019164

int FUN_08019164(void)

{
  dword dVar1;
  char cVar2;
  char cVar3;
  ushort uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  ushort uVar9;
  ushort uVar10;
  ushort uVar11;
  
  FUN_080185a0();
  DAT_2000de71 = '\x01';
  FUN_08018518();
  FUN_08018244();
  uVar5 = FUN_08000c64(1);
  if ((uVar5 & 1) != 0) {
    DAT_2000dec0 = 0;
    DAT_2000debe = 0;
    DAT_2000debc = 1;
    return 1;
  }
  FUN_08018518();
  FUN_08010658(0,1,1);
  FUN_080181dc(0xf800);
  DAT_2000de71 = DAT_2000de71 + '\x01';
  do {
    iVar6 = FUN_080185a0();
    if (iVar6 != 0) {
      return iVar6;
    }
    uVar4 = FUN_08000c64(1);
  } while ((uVar4 & 1) == 0);
  DAT_2000de71 = DAT_2000de71 + '\x01';
  uVar5 = 0x40;
  uVar11 = 0;
  do {
    FUN_08018518();
    FUN_080013c8(0,0x27);
    FUN_080013c8(2,0x27,1);
    FUN_080181dc(uVar5 | 1);
    DAT_424102ac = 1;
    do {
      do {
        uVar7 = FUN_080185a0();
      } while (uVar7 == 0);
    } while (((uVar7 & 0xfffffffd) != 0x10) && (uVar7 != 0x17));
    DAT_2000de71 = DAT_2000de71 + '\x01';
    FUN_080181dc(uVar5 >> 1);
    iVar6 = 0;
    uVar9 = 0;
    uVar10 = 1;
    do {
      dVar1 = TIM10_CNT;
      uVar7 = DAT_2000df00;
      if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
        uVar7 = DAT_2000df00 + 1;
      }
      uVar7 = dVar1 | (uVar7 >> 1) << 0x10;
      if (uVar10 == 1) {
        cVar2 = FUN_08012550();
        DAT_424102ac = 0;
      }
      else {
        cVar2 = FUN_0801255c();
        DAT_424102ac = 1;
      }
      do {
        dVar1 = TIM10_CNT;
        uVar8 = DAT_2000df00;
        if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
          uVar8 = DAT_2000df00 + 1;
        }
        uVar8 = (dVar1 | (uVar8 >> 1) << 0x10) - uVar7;
        if (42000 < uVar8) {
          uVar9 = uVar9 | uVar10;
          goto LAB_0801928c;
        }
        if (uVar10 == 1) {
          cVar3 = FUN_08012550();
        }
        else {
          cVar3 = FUN_0801255c();
        }
      } while (cVar3 == cVar2);
      if ((char)(cVar3 - cVar2) != '\x01') {
        uVar9 = uVar9 | uVar10 << 2;
      }
LAB_0801928c:
      *(short *)(&DAT_2000decc + iVar6 * 2) = (short)uVar8;
      do {
        dVar1 = TIM10_CNT;
        uVar8 = DAT_2000df00;
        if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
          uVar8 = DAT_2000df00 + 1;
        }
      } while ((dVar1 | (uVar8 >> 1) << 0x10) - uVar7 < 0x19a280);
      iVar6 = iVar6 + 1;
      uVar10 = uVar10 ^ 3;
    } while (iVar6 != 0x14);
    if (uVar9 != 0) {
      DAT_2000debc = uVar11 + 3;
      DAT_2000debe = uVar9;
      DAT_2000dec0 = 0;
      return 1;
    }
    DAT_2000de71 = DAT_2000de71 + '\x01';
    uVar5 = uVar5 >> 2;
    if (uVar11 != 0) {
      return 0;
    }
    uVar11 = uVar4 & 1;
  } while( true );
}



// ---- FUN_08019340 @ 08019340

void FUN_08019340(undefined2 param_1)

{
  DAT_2000deb4._0_2_ = param_1;
  return;
}



// ---- FUN_0801934c @ 0801934c

void FUN_0801934c(int param_1,int param_2)

{
  uint uVar1;
  
  uVar1 = 1 << (param_1 + 0x10U & 0xff);
  if (param_2 == 0) {
    DAT_2000deb4 = DAT_2000deb4 & ~uVar1;
    if (param_1 == 4) {
      DAT_2000def4 = '\0';
    }
  }
  else {
    DAT_2000deb4 = uVar1 | DAT_2000deb4;
    switch(param_1) {
    case 4:
      DAT_2000def4 = '\x01';
      break;
    case 5:
      if (DAT_2000def4 == '\0') {
        DAT_2000dec7 = 0x10;
      }
      else {
        DAT_2000dec7 = 0x14;
      }
      break;
    case 6:
      if (DAT_2000def4 == '\0') {
        DAT_2000dec7 = 0x11;
      }
      else {
        DAT_2000dec7 = 0x18;
      }
      break;
    case 7:
      if (DAT_2000def4 == '\0') {
        DAT_2000dec7 = 0x12;
      }
      else {
        DAT_2000dec7 = 0x19;
      }
    }
  }
  return;
}



// ---- FUN_080193cc @ 080193cc

uint FUN_080193cc(void)

{
  return (DAT_2000deb4 & 0x1fffff) >> 0x14;
}



// ---- FUN_080193dc @ 080193dc

int FUN_080193dc(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  ushort uVar1;
  undefined2 uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  undefined4 local_20;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  
  local_20 = param_1;
  uStack_1c = param_2;
  uStack_18 = param_3;
  FUN_08001414(2,0);
  local_20 = CONCAT22(local_20._2_2_,0x108);
  uVar2 = FUN_08001334();
  local_20 = CONCAT22(uVar2,(undefined2)local_20);
  FUN_08018190(0,1000);
  uVar6 = 0;
  while( true ) {
    if (DAT_2000dec6 < 4) {
      uVar1 = *(ushort *)((int)&local_20 + uVar6 * 2);
      FUN_080013c8(2,0x24,0);
      FUN_080013c8(2,0x25,0);
      if (uVar6 == 0) {
        FUN_080013c8(0,0x24,1);
        FUN_080013c8(0,0x25,0);
      }
      else {
        FUN_080013c8(0,0x24);
        FUN_080013c8(0,0x25,1);
      }
      uVar4 = (uint)(uVar1 >> 8);
      uVar5 = uVar4;
      if (uVar4 < 0x25) {
        uVar5 = (int)&PTR_FUN_0801882c_1_0801ba9c + uVar4;
      }
      uVar7 = (uint)(byte)uVar1;
      if (uVar4 < 0x25) {
        uVar5 = (uint)*(byte *)(uVar5 + 0x42);
      }
      else {
        uVar5 = 0xff;
      }
      if (uVar7 < 0x25) {
        uVar4 = (uint)(byte)(&DAT_0801bade)[uVar7];
      }
      else {
        uVar4 = 0xff;
      }
      FUN_08001414(0,0,uVar4 + uVar5 * 0x100);
    }
    iVar3 = FUN_0801857e(0);
    if (iVar3 != 0) {
      FUN_08018190(0,1000);
      uVar6 = uVar6 ^ 1;
    }
    iVar3 = FUN_080185a0();
    if (iVar3 != 0) break;
    iVar3 = FUN_080193cc();
    if (iVar3 != 0) {
      return 0x14;
    }
  }
  return iVar3;
}



// ---- FUN_080194d4 @ 080194d4

void FUN_080194d4(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  undefined4 extraout_r2;
  undefined4 uVar2;
  
  bVar1 = param_1 != 0;
  if (bVar1) {
    uVar2 = 0x3ff;
  }
  else {
    uVar2 = 0;
  }
  FUN_08010764(4,uVar2);
  FUN_08010764(5,uVar2);
  FUN_08010764(6,uVar2);
  FUN_08010764(7,uVar2);
  FUN_08010764(8,uVar2);
  FUN_08010764(9,uVar2);
  FUN_08010764(10,uVar2);
  FUN_08010764(0xb,uVar2);
  FUN_080104a4(0,bVar1);
  FUN_080104a4(1,bVar1);
  FUN_080104a4(2,bVar1);
  FUN_080104a4(3,bVar1,extraout_r2,param_4);
  return;
}



// ---- FUN_08019564 @ 08019564

void FUN_08019564(int param_1)

{
  if (param_1 == 0) {
    FUN_080181dc(0xffff);
    return;
  }
  FUN_08001414(2,0);
  FUN_08001414(0,0,1 << (param_1 - 1U & 0xff) & 0xffff);
  return;
}



// ---- FUN_08019594 @ 08019594

void FUN_08019594(int param_1)

{
  undefined4 uVar1;
  
  param_1 = param_1 * 6;
  if ((&DAT_0801bd2b)[param_1] != '\0') {
    if (*(short *)(&DAT_0801bd2c + param_1) == 0) {
      uVar1 = 1;
      goto LAB_080195cc;
    }
    if (*(short *)(&DAT_0801bd2e + param_1) == 0) {
      FUN_080013c8(0,0x25);
      FUN_080013c8(2,0x25,1);
      return;
    }
  }
  uVar1 = 0;
LAB_080195cc:
  FUN_080013c8(0,0x25,uVar1);
  FUN_080013c8(2,0x25,0);
  return;
}



// ---- FUN_080195ec @ 080195ec

undefined2 FUN_080195ec(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  char cVar1;
  int iVar2;
  int iVar3;
  
  iVar2 = param_1 * 6;
  iVar3 = (int)&PTR_FUN_0801882c_1_0801ba9c + iVar2;
  cVar1 = (&DAT_0801bd2b)[iVar2];
  if (cVar1 == '\0') {
    FUN_080013c8(0,0x25,0,iVar3,param_4);
    FUN_080013c8(2,0x25,0);
    if (param_2 != 0) {
LAB_0801963e:
      FUN_080181ac(cVar1);
      return *(undefined2 *)(&DAT_0801bd2c + param_1 * 6);
    }
  }
  else {
    if (param_2 != 0) {
      FUN_080013c8(0,0x25,1,iVar3,param_4);
      FUN_080013c8(2,0x25,0);
      goto LAB_0801963e;
    }
    if ((*(short *)(&DAT_0801bd2e + iVar2) == 0) &&
       (iVar3 = 0, *(short *)(&DAT_0801bd2c + iVar2) != 0)) {
      FUN_08019594();
    }
    else {
      FUN_080013c8(0,0x25,0,iVar3,param_4);
      FUN_080013c8(2,0x25,0);
    }
  }
  FUN_080181ac(0);
  return *(undefined2 *)(&DAT_0801bd2e + param_1 * 6);
}



// ---- FUN_0801967c @ 0801967c

void FUN_0801967c(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  if ((byte)(&DAT_0801bd2a)[param_1 * 6] < 0x12) {
    DAT_2000def5 = 3;
    FUN_080013c8(0,0x27);
    FUN_080013c8(2,0x27,0,param_4);
    return;
  }
  DAT_2000def5 = 0;
  FUN_080013c8(0,0x27);
  FUN_080013c8(2,0x27,1,param_4);
  return;
}



// ---- FUN_080196d4 @ 080196d4

void FUN_080196d4(char param_1)

{
  dword dVar1;
  dword dVar2;
  uint uVar3;
  uint uVar4;
  
  param_1 = param_1 + '\x02';
  dVar1 = TIM10_CNT;
  uVar3 = DAT_2000df00;
  if (((DAT_2000df00 & 1) != 0) && (dVar1 < 0x4000)) {
    uVar3 = DAT_2000df00 + 1;
  }
  DAT_424102ac = 0;
  do {
    dVar2 = TIM10_CNT;
    uVar4 = DAT_2000df00;
    if (((DAT_2000df00 & 1) != 0) && (dVar2 < 0x4000)) {
      uVar4 = DAT_2000df00 + 1;
    }
  } while ((dVar2 | (uVar4 >> 1) << 0x10) - (dVar1 | (uVar3 >> 1) << 0x10) < 0x14821);
  dVar1 = TIM10_CNT;
  uVar3 = DAT_2000df00;
  if (((DAT_2000df00 & 1) != 0) && (dVar1 < 0x4000)) {
    uVar3 = DAT_2000df00 + 1;
  }
  DAT_424102ac = 1;
  do {
    dVar2 = TIM10_CNT;
    uVar4 = DAT_2000df00;
    if (((DAT_2000df00 & 1) != 0) && (dVar2 < 0x4000)) {
      uVar4 = DAT_2000df00 + 1;
    }
  } while ((dVar2 | (uVar4 >> 1) << 0x10) - (dVar1 | (uVar3 >> 1) << 0x10) < 0x668a1);
  do {
    dVar1 = TIM10_CNT;
    uVar3 = DAT_2000df00;
    if (((DAT_2000df00 & 1) != 0) && (dVar1 < 0x4000)) {
      uVar3 = DAT_2000df00 + 1;
    }
    DAT_424102ac = 0;
    do {
      dVar2 = TIM10_CNT;
      uVar4 = DAT_2000df00;
      if (((DAT_2000df00 & 1) != 0) && (dVar2 < 0x4000)) {
        uVar4 = DAT_2000df00 + 1;
      }
    } while ((dVar2 | (uVar4 >> 1) << 0x10) - (dVar1 | (uVar3 >> 1) << 0x10) < 0x14821);
    dVar1 = TIM10_CNT;
    uVar3 = DAT_2000df00;
    if (((DAT_2000df00 & 1) != 0) && (dVar1 < 0x4000)) {
      uVar3 = DAT_2000df00 + 1;
    }
    DAT_424102ac = 1;
    do {
      dVar2 = TIM10_CNT;
      uVar4 = DAT_2000df00;
      if (((DAT_2000df00 & 1) != 0) && (dVar2 < 0x4000)) {
        uVar4 = DAT_2000df00 + 1;
      }
    } while ((dVar2 | (uVar4 >> 1) << 0x10) - (dVar1 | (uVar3 >> 1) << 0x10) < 0x14821);
    param_1 = param_1 + -1;
  } while (param_1 != '\0');
  dVar1 = TIM10_CNT;
  uVar3 = DAT_2000df00;
  if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar1 < 0x4000)) {
    uVar3 = DAT_2000df00 + 1;
  }
  DAT_424102ac = 1;
  do {
    dVar2 = TIM10_CNT;
    uVar4 = DAT_2000df00;
    if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar2 < 0x4000)) {
      uVar4 = DAT_2000df00 + 1;
    }
  } while ((dVar2 | (uVar4 >> 1) << 0x10) - (dVar1 | (uVar3 >> 1) << 0x10) < 0x668a1);
  return;
}



// ---- FUN_0801983c @ 0801983c

void FUN_0801983c(int param_1)

{
  byte bVar1;
  int iVar2;
  undefined4 uVar3;
  
  uVar3 = 0;
  bVar1 = (&DAT_0801bd2a)[param_1 * 6];
  iVar2 = 0;
  do {
    if ((bVar1 < 0x12) && (iVar2 == 0xc)) {
      if (DAT_2000def5 == '\x02') {
        uVar3 = 0x200;
      }
      else if (DAT_2000def5 == '\x01') {
        uVar3 = 0x3ff;
      }
      FUN_08010764(0xc,uVar3);
    }
    else {
      FUN_08010764(iVar2,*(undefined2 *)(&DAT_0801bd90 + iVar2 * 2 + param_1 * 0x1e));
    }
    iVar2 = iVar2 + 1;
  } while (iVar2 != 0xf);
  return;
}



// ---- FUN_080198a4 @ 080198a4

void FUN_080198a4(undefined4 param_1)

{
  FUN_0801967c();
  FUN_08019564(param_1);
  FUN_0801983c(param_1);
  FUN_08019594(param_1);
  return;
}



// ---- FUN_080198c2 @ 080198c2

int FUN_080198c2(void)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;
  uint uVar4;
  char cVar5;
  uint uVar6;
  int iVar7;
  byte bVar8;
  uint uVar9;
  uint uVar10;
  bool bVar11;
  
  FUN_08018518();
  FUN_08018264();
  DAT_424102ac = 1;
  FUN_080198a4(0);
  FUN_08018190(0,5);
  iVar7 = 0;
  bVar8 = 0;
  uVar6 = 0;
  uVar10 = 0;
  do {
    do {
      iVar1 = FUN_080185a0();
      if (iVar1 != 0) {
        if (iVar1 == 0x12) {
          uVar6 = uVar6 + 1 & 0xff;
          if (0x10 < uVar6) {
            return 0x12;
          }
        }
        else {
          if (iVar1 == 0x10) {
            if (iVar7 == 0) {
              uVar3 = FUN_080195ec(uVar6,1);
              FUN_08018190(2,uVar3);
              iVar7 = 1;
            }
            goto LAB_08019930;
          }
          if (iVar1 != 0x11) {
            return iVar1;
          }
          if (uVar6 != 0) {
            uVar6 = uVar6 - 1 & 0xff;
          }
        }
        if (iVar7 != 0) {
          FUN_080195ec(uVar6,0);
        }
        FUN_080198a4(uVar6);
        iVar7 = 0;
      }
LAB_08019930:
      iVar1 = FUN_0801857e(2);
      if (iVar1 != 0) {
        if (*(short *)(&DAT_0801bd2e + uVar6 * 6) == 0) {
          if (*(short *)(&DAT_0801bd2c + uVar6 * 6) == 0) {
            if (iVar7 == 0) {
              FUN_080195ec(uVar6,1);
              FUN_08018190(2,200);
              iVar7 = iVar1;
            }
          }
          else if (iVar7 != 0) {
            FUN_080195ec(uVar6,0);
            iVar7 = 0;
          }
        }
        else if (iVar7 == 0) {
          uVar3 = FUN_080195ec(uVar6,1);
          FUN_08018190(2,uVar3);
          iVar7 = iVar1;
        }
        else {
          uVar3 = FUN_080195ec(uVar6,0);
          FUN_08018190(2,uVar3);
          iVar7 = 0;
        }
      }
      iVar1 = FUN_0801857e(0);
    } while (iVar1 == 0);
    uVar9 = (uint)(ushort)DAT_2000deb4;
    if (uVar9 != uVar10) {
      uVar2 = 0;
      do {
        uVar4 = uVar2 + 1;
        if (((int)(uVar9 & ~uVar10) >> (uVar2 & 0xff)) << 0x1f < 0) {
          bVar11 = uVar6 == (uVar4 & 0xff);
          uVar6 = uVar4 & 0xff;
          if (bVar11) {
            uVar6 = 0;
          }
          if (iVar7 != 0) {
            FUN_080195ec(uVar6,0);
          }
          FUN_080198a4(uVar6);
          iVar7 = 0;
          break;
        }
        uVar2 = uVar4;
      } while (uVar4 != 0x10);
    }
    uVar10 = (uint)(byte)(&DAT_0801bd2a)[uVar6 * 6];
    if (uVar10 < 0x12) {
      if (DAT_2000def5 == '\0') {
        uVar6 = uVar6 + 1 & 0xff;
        if (0x10 < uVar6) {
          return 0x12;
        }
        if (iVar7 != 0) {
          FUN_080195ec(uVar6);
        }
        FUN_080198a4(uVar6);
        iVar7 = 0;
      }
      else {
        uVar2 = FUN_08000c4c(uVar10);
        uVar2 = (uVar2 & 0x3ffff) >> 2;
        if (uVar2 < 8) {
          FUN_080013c8(0,0x24);
          FUN_080013c8(2,0x24,1);
          cVar5 = '\x03';
        }
        else if (uVar10 - 0x10 < 2) {
          if (uVar2 < 0x3a0) {
            if (0x4f < uVar2 - 0x1c0) goto LAB_080199de;
LAB_08019a54:
            FUN_080013c8(0,0x24);
            FUN_080013c8(2,0x24,0);
            cVar5 = '\x02';
          }
          else {
LAB_08019a6c:
            FUN_080013c8(0,0x24,1);
            FUN_080013c8(2,0x24,0);
            cVar5 = '\x01';
          }
        }
        else {
          if ((uVar10 & 0xf7) == 1) {
            if (0x2df < uVar2) goto LAB_08019a6c;
            if (uVar2 - 0x100 < 0x80) goto LAB_08019a54;
          }
LAB_080199de:
          cVar5 = '\0';
        }
        if (DAT_2000def5 == cVar5) {
          if (DAT_2000def6 == 0) {
            DAT_2000def5 = cVar5 + -1;
            DAT_2000def6 = 100;
            FUN_0801983c(uVar6);
          }
          else {
            DAT_2000def6 = DAT_2000def6 + -1;
          }
        }
        else {
          DAT_2000def6 = 100;
        }
      }
    }
    bVar8 = bVar8 + 1;
    if (0x28 < bVar8) {
      FUN_080196d4(uVar6);
      bVar8 = 0;
    }
    FUN_08018190(0,5);
    uVar10 = uVar9;
  } while( true );
}



// ---- FUN_08019b14 @ 08019b14

uint FUN_08019b14(void)

{
  uint uVar1;
  
  do {
    while( true ) {
      if (DAT_2000de71 == 0) {
        DAT_2000de71 = 1;
      }
      if (1 < DAT_2000de71) {
        DAT_2000de71 = DAT_2000de71 - 1;
        return 0;
      }
      uVar1 = FUN_080198c2();
      if (uVar1 < 0x18) break;
LAB_08019b4e:
      if (uVar1 != 0x16) {
        return uVar1;
      }
LAB_08019b52:
      DAT_2000de71 = DAT_2000de71 - 1;
    }
    if (-1 < (int)((0x850001U >> (uVar1 & 0xff)) << 0x1f)) {
      if (uVar1 != 0x11) goto LAB_08019b4e;
      goto LAB_08019b52;
    }
    DAT_2000de71 = DAT_2000de71 + 1;
  } while( true );
}



// ---- FUN_08019b64 @ 08019b64

void FUN_08019b64(int param_1,undefined4 param_2)

{
  short sVar1;
  dword dVar2;
  dword dVar3;
  undefined4 uVar4;
  short *psVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  
  DAT_2000deb8 = 0;
  psVar5 = (short *)0x0;
  do {
    sVar1 = *psVar5;
    psVar5 = psVar5 + 1;
    DAT_2000deb8 = DAT_2000deb8 + sVar1;
  } while (psVar5 != (short *)0x8000);
  psVar5 = (short *)&DAT_00010000;
  do {
    sVar1 = *psVar5;
    psVar5 = psVar5 + 1;
    DAT_2000deb8 = DAT_2000deb8 + sVar1;
  } while (psVar5 != (short *)0x20000);
  iVar7 = param_1;
  FUN_080006a2();
  FUN_080007dc();
  FUN_080106ac();
  FUN_08010b3c();
  DAT_2000dec2 = 0;
  if (param_1 == 0x20) {
    iVar6 = 0xb0;
  }
  else if (param_1 == 0x21) {
    iVar6 = 0x70;
  }
  else {
    iVar6 = 0;
  }
  if (iVar6 << 0x1b < 0) {
    FUN_0801934c(4,1,iVar6 << 0x1b,0,iVar7,param_2);
  }
  if (iVar6 << 0x1a < 0) {
    FUN_0801934c(5,1);
  }
  if (iVar6 << 0x19 < 0) {
    FUN_0801934c(6,1);
  }
  if (iVar6 << 0x18 < 0) {
    FUN_0801934c(7,1);
  }
  FUN_08001414(0,0,0xffff);
  FUN_080185a0();
  FUN_08018264();
  DAT_2000dec7 = 0;
  if (param_1 == 0x20) {
    FUN_080013c8(2,0x24,0);
    FUN_080013c8(2,0x25,0);
    FUN_080013c8(2,0x26,0);
    FUN_080013c8(0,0x27,1);
    uVar4 = FUN_080193dc();
    switch(uVar4) {
    case 0x10:
      iVar7 = 5;
      break;
    case 0x11:
      iVar7 = 6;
      break;
    case 0x12:
      iVar7 = 7;
      break;
    default:
      iVar7 = 4;
      break;
    case 0x17:
switchD_08019c3c_caseD_17:
      iVar7 = 0;
    }
  }
  else {
    FUN_080013c8(2,0x24,0);
    FUN_080013c8(2,0x25,0);
    FUN_080013c8(0,0x26,1);
    FUN_080013c8(2,0x27,0);
    uVar4 = FUN_080193dc();
    switch(uVar4) {
    case 0x10:
      iVar7 = 1;
      break;
    case 0x11:
    case 0x17:
      iVar7 = 2;
      break;
    case 0x12:
      iVar7 = 3;
      break;
    default:
      goto switchD_08019c3c_caseD_17;
    }
  }
  uVar8 = 0;
  FUN_08001858(3,0,0,0,0,0);
  if (iVar7 != 3) {
    FUN_080176c0();
    FUN_080157a0();
    FUN_08015dc4();
    FUN_08010a80();
    dVar2 = TIM10_CNT;
    do {
      do {
        if (uVar8 == 0x348) {
          DAT_42410294 = 1;
          goto LAB_08019c84;
        }
        dVar3 = TIM10_CNT;
      } while ((dVar3 - ((dVar2 & 0xffff) + uVar8 & 0xffff) & 0xffff) < 0x54);
      uVar8 = uVar8 + 0x54 & 0xffff;
    } while( true );
  }
  FUN_080155c0();
  dVar2 = TIM10_CNT;
  uVar8 = DAT_2000df00;
  if (((int)(DAT_2000df00 << 0x1f) < 0) && (dVar2 < 0x4000)) {
    uVar8 = DAT_2000df00 + 1;
  }
  DAT_2000dec8 = dVar2 | (uVar8 >> 1) << 0x10;
LAB_08019c84:
  FUN_080194d4(0);
  FUN_08001414(0,0,1 << iVar7 & 0xffff);
  FUN_08018264();
  FUN_08018478(0);
  DAT_2000de70 = (undefined1)iVar7;
  DAT_2000def8 = (&DAT_0801bf90)[iVar7 * 2];
  DAT_2000defc = (&DAT_0801bf94)[iVar7 * 8];
  DAT_2000de8c = 0;
LAB_08019cc6:
  do {
    FUN_08018518();
    DAT_2000dec5 = *(byte *)(DAT_2000def8 + (uint)DAT_2000de8c);
    uVar8 = (*(code *)(&PTR_LAB_08018440_1_0801bfd0)[DAT_2000dec5])();
    if (uVar8 == 1) {
      DAT_2000deba = (ushort)*(byte *)(DAT_2000def8 + (uint)DAT_2000de8c);
      iVar7 = 0;
      do {
        FUN_08010658(2,iVar7,1);
        iVar6 = iVar7 + 1;
        FUN_08010658(0,iVar7);
        iVar7 = iVar6;
      } while (iVar6 != 3);
      FUN_080181dc(0xffff);
      FUN_080013c8(2,0x24,1);
      FUN_080013c8(0,0x24);
      FUN_080013c8(2,0x25,1);
      FUN_080013c8(0,0x25);
      FUN_080013c8(2,0x26,1);
      FUN_080013c8(0,0x26);
      FUN_080013c8(2,0x27,1);
      FUN_080013c8(0,0x27);
      DAT_2000dec4 = '\x01';
LAB_08019ef4:
      FUN_08018264();
switchD_08019d9e_caseD_15:
      iVar7 = FUN_080185a0();
      if ((iVar7 == 0x10) || (iVar7 == 0x17)) break;
      switch(iVar7) {
      case 0x14:
      case 0x16:
        if (DAT_2000dec4 != '\0') {
          if (DAT_2000dec4 == '\x03') {
            DAT_2000dec4 = '\x01';
          }
          else {
            DAT_2000dec4 = DAT_2000dec4 + '\x01';
          }
          if (DAT_2000dec4 == '\x02') {
            FUN_080181dc((DAT_2000debc & 0x3fff) + 0x4000);
          }
          else if (DAT_2000dec4 == '\x03') {
            if (DAT_2000dec0 == 0) {
              FUN_080181dc(DAT_2000debe & 0x3fff | 0x8000);
            }
            else {
              FUN_080181dc(DAT_2000debe);
            }
          }
          else if (DAT_2000dec4 == '\x01') {
            FUN_080181f6();
          }
        }
      default:
        goto switchD_08019d9e_caseD_15;
      case 0x18:
        if (DAT_2000de8c != 0) {
          DAT_2000de8c = DAT_2000de8c - 1;
LAB_08019db6:
          DAT_2000de71 = '\0';
          DAT_2000dec5 = *(byte *)(DAT_2000def8 + (uint)DAT_2000de8c);
        }
        break;
      case 0x19:
        if ((int)(uint)DAT_2000de8c < (int)(DAT_2000defc - 1)) {
          DAT_2000de8c = DAT_2000de8c + 1;
          goto LAB_08019db6;
        }
      }
      FUN_08018518();
      goto switchD_08019d9e_caseD_15;
    }
    FUN_08018518();
    if (uVar8 == 0x14) goto LAB_08019ef4;
    if (uVar8 < 0x15) {
      if (uVar8 == 0) {
LAB_08019e46:
        if ((int)(uint)DAT_2000de8c < (int)(DAT_2000defc - 1)) {
          DAT_2000de8c = DAT_2000de8c + 1;
          DAT_2000de71 = '\x01';
        }
      }
      else if ((uVar8 == 0x11) && (DAT_2000de71 != '\0')) {
        DAT_2000de71 = DAT_2000de71 + -1;
      }
      goto LAB_08019cc6;
    }
    if (uVar8 == 0x18) {
      if (DAT_2000de8c != 0) {
        DAT_2000de8c = DAT_2000de8c - 1;
        goto LAB_08019f0e;
      }
    }
    else if ((uVar8 == 0x19) || (uVar8 == 0x17)) goto LAB_08019e46;
  } while( true );
  if (DAT_2000de71 == '\0') {
LAB_08019f0e:
    DAT_2000de71 = '\x01';
  }
  goto LAB_08019cc6;
}



// ---- FUN_0801a1a4 @ 0801a1a4

ulonglong FUN_0801a1a4(uint param_1)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  uint in_r12;
  bool bVar6;
  bool bVar7;
  
  if (param_1 == 0) {
    return 0;
  }
  uVar1 = 0;
  iVar4 = LZCOUNT(param_1);
  uVar5 = iVar4 + 0x15;
  bVar7 = SBORROW4(uVar5,0x20);
  uVar2 = iVar4 - 0xb;
  bVar6 = uVar2 == 0;
  uVar3 = uVar2;
  if (uVar5 < 0x20) {
    bVar7 = SCARRY4(uVar2,0xc);
    uVar3 = iVar4 + 1;
    bVar6 = uVar3 == 0;
    if (!bVar6 && -0xd < (int)uVar2) {
      uVar1 = param_1 << uVar5;
      param_1 = param_1 >> (0xc - uVar3 & 0xff);
      goto LAB_0801a0b0;
    }
    uVar2 = uVar5;
  }
  if (bVar6 || (int)uVar3 < 0 != bVar7) {
    in_r12 = 0x20 - uVar2;
  }
  param_1 = param_1 << (uVar2 & 0xff);
  if (bVar6 || (int)uVar3 < 0 != bVar7) {
    param_1 = param_1 | 0U >> (in_r12 & 0xff);
    uVar1 = 0 << (uVar2 & 0xff);
  }
LAB_0801a0b0:
  if (uVar5 < 0x433) {
    return CONCAT44(param_1 + (0x432 - uVar5) * 0x100000,uVar1);
  }
  uVar2 = ~(0x432 - uVar5);
  if (0x1e < (int)uVar2) {
    return (ulonglong)(param_1 >> (uVar2 - 0x1f & 0xff));
  }
  if (uVar2 - 0x13 == 0 || (int)(uVar2 - 0x1f) < -0xc) {
    uVar2 = uVar2 + 1;
    return CONCAT44(param_1 >> (uVar2 & 0xff),
                    uVar1 >> (uVar2 & 0xff) | param_1 << (0x20 - uVar2 & 0xff));
  }
  uVar2 = 0xc - (uVar2 - 0x13);
  return (ulonglong)(uVar1 >> (0x20 - uVar2 & 0xff) | param_1 << (uVar2 & 0xff));
}



// ---- FUN_0801a298 @ 0801a298

ulonglong FUN_0801a298(undefined4 param_1,uint param_2,uint param_3,uint param_4)

{
  ulonglong uVar1;
  longlong lVar2;
  uint uVar3;
  uint extraout_r2;
  uint extraout_r3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  uint unaff_r5;
  uint uVar7;
  uint uVar8;
  uint extraout_r12;
  uint uVar9;
  bool bVar10;
  bool bVar11;
  bool bVar12;
  ulonglong uVar13;
  
  uVar13 = CONCAT44(param_2,param_1);
  uVar8 = 0x7ff;
  uVar4 = param_2 >> 0x14 & 0x7ff;
  bVar10 = uVar4 == 0;
  if (!bVar10) {
    unaff_r5 = param_4 >> 0x14 & 0x7ff;
    bVar10 = unaff_r5 == 0;
  }
  if (!bVar10) {
    bVar10 = uVar4 == 0x7ff;
  }
  if (!bVar10) {
    bVar10 = unaff_r5 == 0x7ff;
  }
  if (bVar10) {
    uVar13 = FUN_0801a474();
    param_3 = extraout_r2;
    param_4 = extraout_r3;
    uVar8 = extraout_r12;
  }
  uVar3 = (uint)(uVar13 >> 0x20);
  uVar7 = (uint)uVar13;
  iVar5 = uVar4 + unaff_r5;
  uVar4 = uVar3 ^ param_4;
  uVar3 = uVar3 & ~(uVar8 << 0x15);
  param_4 = param_4 & ~(uVar8 << 0x15);
  bVar10 = (uVar3 & 0xfffff) == 0;
  bVar11 = uVar7 == 0 && bVar10;
  if (uVar7 != 0 || !bVar10) {
    bVar11 = param_3 == 0 && (param_4 & 0xfffff) == 0;
  }
  uVar3 = uVar3 | 0x100000;
  param_4 = param_4 | 0x100000;
  if (bVar11) {
    uVar7 = uVar7 | param_3;
    param_4 = (uVar4 & 0x80000000 | uVar3) ^ param_4;
    uVar4 = uVar8 >> 1;
    bVar11 = SBORROW4(iVar5,uVar4);
    uVar6 = iVar5 - uVar4;
    bVar10 = uVar6 == 0;
    uVar3 = uVar6;
    if (!bVar10 && (int)uVar4 <= iVar5) {
      bVar11 = SBORROW4(uVar8,uVar6);
      uVar3 = uVar8 - uVar6;
      bVar10 = uVar8 == uVar6;
    }
    if (!bVar10 && (int)uVar3 < 0 == bVar11) {
      return CONCAT44(param_4 | uVar6 * 0x100000,uVar7);
    }
    param_4 = param_4 | 0x100000;
    uVar4 = 0;
    bVar11 = SBORROW4(uVar6,1);
    uVar6 = uVar6 - 1;
    bVar10 = uVar6 == 0;
    uVar8 = uVar6;
  }
  else {
    uVar1 = (uVar13 & 0xffffffff) * (ulonglong)param_3;
    uVar13 = (uVar13 & 0xffffffff) * (ulonglong)param_4 +
             (ulonglong)uVar3 * (ulonglong)param_3 + (uVar1 >> 0x20);
    uVar9 = (uint)uVar13;
    lVar2 = (ulonglong)uVar3 * (ulonglong)param_4 + (uVar13 >> 0x20);
    uVar8 = (uint)lVar2;
    uVar7 = (uint)((ulonglong)lVar2 >> 0x20);
    if ((int)uVar1 != 0) {
      uVar9 = uVar9 | 1;
    }
    uVar6 = (iVar5 + -0x3ff) - (uint)(uVar7 < 0x200);
    if (uVar7 < 0x200) {
      bVar10 = (uVar9 & 0x80000000) != 0;
      uVar9 = uVar9 << 1;
      lVar2 = CONCAT44(uVar7 * 2 + (uint)(CARRY4(uVar8,uVar8) || CARRY4(uVar8 * 2,(uint)bVar10)),
                       uVar8 * 2 + (uint)bVar10);
    }
    param_4 = uVar4 & 0x80000000 | (int)((ulonglong)lVar2 >> 0x20) << 0xb | (uint)lVar2 >> 0x15;
    uVar7 = (uint)lVar2 << 0xb | uVar9 >> 0x15;
    uVar4 = uVar9 * 0x800;
    bVar12 = 0xfc < uVar6;
    bVar11 = SBORROW4(uVar6,0xfd);
    uVar3 = uVar6 - 0xfd;
    bVar10 = uVar3 == 0;
    uVar8 = uVar3;
    if (bVar12 && !bVar10) {
      bVar12 = 0x6ff < uVar3;
      bVar11 = SBORROW4(uVar3,0x700);
      uVar8 = uVar6 - 0x7fd;
      bVar10 = uVar3 == 0x700;
    }
    if (!bVar12 || bVar10) {
      bVar10 = 0x7fffffff < uVar4;
      if (uVar4 == 0x80000000) {
        bVar10 = (uVar9 >> 0x15 & 1) != 0;
      }
      return CONCAT44(param_4 + uVar6 * 0x100000 + (uint)CARRY4(uVar7,(uint)bVar10),uVar7 + bVar10);
    }
  }
  if (!bVar10 && (int)uVar8 < 0 == bVar11) {
    return (ulonglong)(param_4 & 0x80000000 | 0x7ff00000) << 0x20;
  }
  if ((int)uVar6 < -0x35) {
    return (ulonglong)(param_4 & 0x80000000) << 0x20;
  }
  uVar8 = -uVar6;
  uVar3 = uVar8 - 0x20;
  if (0x1f < (int)uVar8) {
    uVar6 = uVar7 >> (uVar3 & 0xff) | param_4 << (0x20 - uVar3 & 0xff);
    uVar8 = (param_4 >> (uVar3 & 0xff) & ~((param_4 & 0x80000000) >> (uVar3 & 0xff))) -
            ((int)uVar6 >> 0x1f);
    if ((uVar4 == 0 && uVar7 << (0x20 - uVar3 & 0xff) == 0) && (uVar6 & 0x7fffffff) == 0) {
      uVar8 = uVar8 & ~(uVar6 >> 0x1f);
    }
    return CONCAT44(param_4,uVar8) & 0x80000000ffffffff;
  }
  if (uVar8 - 0x14 == 0 || (int)uVar3 < -0xc) {
    uVar9 = uVar7 << (uVar6 + 0x20 & 0xff);
    uVar7 = uVar7 >> (uVar8 & 0xff) | param_4 << (uVar6 + 0x20 & 0xff);
    uVar3 = uVar7 + -((int)uVar9 >> 0x1f);
    if (uVar4 == 0 && (uVar9 & 0x7fffffff) == 0) {
      uVar3 = uVar3 & ~(uVar9 >> 0x1f);
    }
    return CONCAT44((param_4 & 0x80000000) +
                    ((param_4 & 0x7fffffff) >> (uVar8 & 0xff)) +
                    (uint)CARRY4(uVar7,-((int)uVar9 >> 0x1f)),uVar3);
  }
  uVar8 = 0xc - (uVar8 - 0x14);
  uVar3 = uVar7 << (uVar8 & 0xff);
  uVar8 = uVar7 >> (0x20 - uVar8 & 0xff) | param_4 << (uVar8 & 0xff);
  uVar7 = uVar8 + -((int)uVar3 >> 0x1f);
  if (uVar4 == 0 && (uVar3 & 0x7fffffff) == 0) {
    uVar7 = uVar7 & ~(uVar3 >> 0x1f);
  }
  return CONCAT44((param_4 & 0x80000000) + (uint)CARRY4(uVar8,-((int)uVar3 >> 0x1f)),uVar7);
}



// ---- FUN_0801a474 @ 0801a474

ulonglong FUN_0801a474(uint param_1,uint param_2,uint param_3,uint param_4)

{
  bool bVar1;
  uint uVar2;
  uint uVar3;
  uint unaff_r4;
  uint uVar4;
  uint uVar5;
  uint in_r12;
  bool bVar6;
  
  uVar4 = in_r12 & param_4 >> 0x14;
  if (unaff_r4 == in_r12 || uVar4 == in_r12) {
    bVar1 = (param_2 & 0x7fffffff) == 0;
    bVar6 = param_1 == 0 && bVar1;
    uVar5 = param_4;
    uVar2 = param_3;
    if (param_1 != 0 || !bVar1) {
      bVar6 = param_3 == 0 && (param_4 & 0x7fffffff) == 0;
      uVar5 = param_2;
      uVar2 = param_1;
    }
    uVar3 = uVar5;
    if (((bVar6) || ((unaff_r4 == in_r12 && (uVar2 != 0 || (uVar5 & 0xfffff) != 0)))) ||
       ((uVar4 == in_r12 &&
        (uVar2 = param_3, uVar3 = param_4, param_3 != 0 || (param_4 & 0xfffff) != 0)))) {
      return CONCAT44(uVar3,uVar2) | 0x7ff8000000000000;
    }
    return (ulonglong)((uVar5 ^ param_4) & 0x80000000 | 0x7ff00000) << 0x20;
  }
  bVar1 = (param_2 & 0x7fffffff) == 0;
  bVar6 = param_1 == 0 && bVar1;
  if (param_1 != 0 || !bVar1) {
    bVar6 = param_3 == 0 && (param_4 & 0x7fffffff) == 0;
  }
  if (bVar6) {
    return (ulonglong)((param_2 ^ param_4) & 0x80000000) << 0x20;
  }
  if (unaff_r4 == 0) {
    uVar5 = param_2 & 0x80000000;
    do {
      uVar2 = param_1 & 0x80000000;
      param_1 = param_1 << 1;
      param_2 = param_2 * 2 + (uint)(uVar2 != 0);
    } while ((param_2 & 0x100000) == 0);
    param_2 = param_2 | uVar5;
    if (uVar4 != 0) {
      return CONCAT44(param_2,param_1);
    }
  }
  do {
    uVar4 = param_3 & 0x80000000;
    param_3 = param_3 << 1;
    param_4 = param_4 * 2 + (uint)(uVar4 != 0);
  } while ((param_4 & 0x100000) == 0);
  return CONCAT44(param_2,param_1);
}



// ---- FUN_0801a4ec @ 0801a4ec

ulonglong FUN_0801a4ec(undefined4 param_1,uint param_2,uint param_3,uint param_4)

{
  uint extraout_r2;
  uint uVar1;
  uint extraout_r3;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint unaff_r5;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint extraout_r12;
  bool bVar12;
  bool bVar13;
  bool bVar14;
  undefined8 uVar15;
  
  uVar15 = CONCAT44(param_2,param_1);
  uVar11 = 0x7ff;
  uVar5 = param_2 >> 0x14 & 0x7ff;
  bVar12 = uVar5 == 0;
  if (!bVar12) {
    unaff_r5 = param_4 >> 0x14 & 0x7ff;
    bVar12 = unaff_r5 == 0;
  }
  if (!bVar12) {
    bVar12 = uVar5 == 0x7ff;
  }
  if (!bVar12) {
    bVar12 = unaff_r5 == 0x7ff;
  }
  if (bVar12) {
    uVar15 = FUN_0801a65a();
    param_3 = extraout_r2;
    param_4 = extraout_r3;
    uVar11 = extraout_r12;
  }
  uVar7 = (uint)((ulonglong)uVar15 >> 0x20);
  uVar9 = (uint)uVar15;
  iVar6 = uVar5 - unaff_r5;
  if (param_3 == 0 && (param_4 & 0xfffff) == 0) {
    uVar5 = (uVar7 ^ param_4) & 0x80000000 | uVar7 & 0xfffff;
    bVar13 = SCARRY4(iVar6,uVar11 >> 1);
    uVar7 = iVar6 + (uVar11 >> 1);
    bVar12 = (int)uVar7 < 0;
    bVar14 = uVar7 == 0;
    if (!bVar14 && bVar12 == bVar13) {
      bVar13 = SBORROW4(uVar11,uVar7);
      bVar12 = (int)(uVar11 - uVar7) < 0;
      bVar14 = uVar11 == uVar7;
    }
    if (!bVar14 && bVar12 == bVar13) {
      return CONCAT44(uVar5 | uVar7 * 0x100000,uVar9);
    }
    uVar5 = uVar5 | 0x100000;
    uVar2 = 0;
    bVar14 = SBORROW4(uVar7,1);
    uVar7 = uVar7 - 1;
    bVar12 = uVar7 == 0;
    uVar11 = uVar7;
  }
  else {
    uVar2 = (param_4 & 0xfffff) << 8 | 0x10000000 | param_3 >> 0x18;
    uVar11 = param_3 << 8;
    uVar8 = (uVar7 & 0xfffff) << 8 | 0x10000000 | uVar9 >> 0x18;
    uVar9 = uVar9 * 0x100;
    uVar5 = (uVar7 ^ param_4) & 0x80000000;
    bVar12 = uVar2 <= uVar8;
    if (uVar8 == uVar2) {
      bVar12 = uVar11 <= uVar9;
    }
    iVar6 = iVar6 + (uint)bVar12;
    uVar7 = iVar6 + 0x3fd;
    if (bVar12 == false) {
      uVar2 = uVar2 >> 1;
      uVar11 = (uint)((param_3 >> 0x18 & 1) != 0) << 0x1f | (param_3 & 0xffffff) << 7;
    }
    uVar10 = uVar9 - uVar11;
    uVar8 = (uVar8 - uVar2) - (uint)(uVar9 < uVar11);
    uVar3 = uVar2 >> 1;
    uVar1 = (uint)((uVar2 & 1) != 0) << 0x1f | uVar11 >> 1;
    uVar9 = 0x100000;
    uVar11 = 0x80000;
    while( true ) {
      bVar12 = uVar1 <= uVar10;
      if (uVar3 < uVar8 || uVar8 - uVar3 < (uint)bVar12) {
        uVar10 = uVar10 - uVar1;
        uVar9 = uVar9 | uVar11;
        uVar8 = (uVar8 - uVar3) - (uint)!bVar12;
      }
      uVar4 = uVar3 >> 1;
      uVar2 = (uint)((uVar3 & 1) != 0) << 0x1f | uVar1 >> 1;
      bVar12 = uVar2 <= uVar10;
      if (uVar4 < uVar8 || uVar8 - uVar4 < (uint)bVar12) {
        uVar10 = uVar10 - uVar2;
        uVar9 = uVar9 | uVar11 >> 1;
        uVar8 = (uVar8 - uVar4) - (uint)!bVar12;
      }
      uVar1 = uVar3 >> 2;
      uVar4 = (uint)((uVar4 & 1) != 0) << 0x1f | uVar2 >> 1;
      bVar12 = uVar4 <= uVar10;
      if (uVar1 < uVar8 || uVar8 - uVar1 < (uint)bVar12) {
        uVar10 = uVar10 - uVar4;
        uVar9 = uVar9 | uVar11 >> 2;
        uVar8 = (uVar8 - uVar1) - (uint)!bVar12;
      }
      uVar3 = uVar3 >> 3;
      uVar1 = (uint)((uVar1 & 1) != 0) << 0x1f | uVar4 >> 1;
      bVar12 = uVar1 <= uVar10;
      if (uVar3 < uVar8 || uVar8 - uVar3 < (uint)bVar12) {
        uVar10 = uVar10 - uVar1;
        uVar9 = uVar9 | uVar11 >> 3;
        uVar8 = (uVar8 - uVar3) - (uint)!bVar12;
      }
      uVar2 = uVar8 | uVar10;
      if (uVar2 == 0) break;
      uVar8 = uVar8 << 4 | uVar10 >> 0x1c;
      uVar10 = uVar10 << 4;
      uVar3 = uVar3 << 3 | uVar1 >> 0x1d;
      uVar1 = (uVar4 >> 1) << 3;
      uVar11 = uVar11 >> 4;
      if (uVar11 == 0) {
        if ((uVar5 & 0x100000) != 0) goto code_r0x0801a60a;
        uVar5 = uVar5 | uVar9;
        uVar9 = 0;
        uVar11 = 0x80000000;
      }
    }
    if ((uVar5 & 0x100000) == 0) {
      uVar5 = uVar5 | uVar9;
      uVar9 = 0;
    }
code_r0x0801a60a:
    bVar13 = 0xfc < uVar7;
    bVar14 = SBORROW4(uVar7,0xfd);
    uVar4 = iVar6 + 0x300;
    bVar12 = uVar4 == 0;
    uVar11 = uVar4;
    if (bVar13 && !bVar12) {
      bVar13 = 0x6ff < uVar4;
      bVar14 = SBORROW4(uVar4,0x700);
      uVar11 = iVar6 - 0x400;
      bVar12 = uVar4 == 0x700;
    }
    if (!bVar13 || bVar12) {
      bVar12 = uVar3 <= uVar8;
      if (uVar8 == uVar3) {
        bVar12 = uVar1 <= uVar10;
      }
      if (uVar8 == uVar3 && uVar10 == uVar1) {
        bVar12 = (uVar9 & 1) != 0;
      }
      return CONCAT44(uVar5 + uVar7 * 0x100000 + (uint)CARRY4(uVar9,(uint)bVar12),uVar9 + bVar12);
    }
  }
  if (!bVar12 && (int)uVar11 < 0 == bVar14) {
    return (ulonglong)(uVar5 & 0x80000000 | 0x7ff00000) << 0x20;
  }
  if ((int)uVar7 < -0x35) {
    return (ulonglong)(uVar5 & 0x80000000) << 0x20;
  }
  uVar11 = -uVar7;
  uVar8 = uVar11 - 0x20;
  if (0x1f < (int)uVar11) {
    uVar7 = uVar9 >> (uVar8 & 0xff) | uVar5 << (0x20 - uVar8 & 0xff);
    uVar11 = (uVar5 >> (uVar8 & 0xff) & ~((uVar5 & 0x80000000) >> (uVar8 & 0xff))) -
             ((int)uVar7 >> 0x1f);
    if ((uVar2 == 0 && uVar9 << (0x20 - uVar8 & 0xff) == 0) && (uVar7 & 0x7fffffff) == 0) {
      uVar11 = uVar11 & ~(uVar7 >> 0x1f);
    }
    return CONCAT44(uVar5,uVar11) & 0x80000000ffffffff;
  }
  if (uVar11 - 0x14 == 0 || (int)uVar8 < -0xc) {
    uVar8 = uVar9 << (uVar7 + 0x20 & 0xff);
    uVar9 = uVar9 >> (uVar11 & 0xff) | uVar5 << (uVar7 + 0x20 & 0xff);
    uVar7 = uVar9 + -((int)uVar8 >> 0x1f);
    if (uVar2 == 0 && (uVar8 & 0x7fffffff) == 0) {
      uVar7 = uVar7 & ~(uVar8 >> 0x1f);
    }
    return CONCAT44((uVar5 & 0x80000000) +
                    ((uVar5 & 0x7fffffff) >> (uVar11 & 0xff)) +
                    (uint)CARRY4(uVar9,-((int)uVar8 >> 0x1f)),uVar7);
  }
  uVar11 = 0xc - (uVar11 - 0x14);
  uVar7 = uVar9 << (uVar11 & 0xff);
  uVar11 = uVar9 >> (0x20 - uVar11 & 0xff) | uVar5 << (uVar11 & 0xff);
  uVar9 = uVar11 + -((int)uVar7 >> 0x1f);
  if (uVar2 == 0 && (uVar7 & 0x7fffffff) == 0) {
    uVar9 = uVar9 & ~(uVar7 >> 0x1f);
  }
  return CONCAT44((uVar5 & 0x80000000) + (uint)CARRY4(uVar11,-((int)uVar7 >> 0x1f)),uVar9);
}



// ---- FUN_0801a65a @ 0801a65a

ulonglong FUN_0801a65a(uint param_1,uint param_2,uint param_3,uint param_4)

{
  uint uVar1;
  bool bVar2;
  uint unaff_r4;
  uint uVar3;
  uint uVar4;
  uint in_r12;
  bool bVar5;
  
  uVar3 = in_r12 & param_4 >> 0x14;
  if (unaff_r4 != in_r12 || uVar3 != in_r12) {
    if (unaff_r4 == in_r12) {
      if (param_1 == 0 && (param_2 & 0xfffff) == 0) {
        if (uVar3 != in_r12) {
LAB_0801a4cc:
          return (ulonglong)((param_2 ^ param_4) & 0x80000000 | 0x7ff00000) << 0x20;
        }
        param_1 = param_3;
        param_2 = param_4;
      }
    }
    else if (uVar3 == in_r12) {
      if (param_3 == 0 && (param_4 & 0xfffff) == 0) {
LAB_0801a490:
        return (ulonglong)((param_2 ^ param_4) & 0x80000000) << 0x20;
      }
      param_1 = param_3;
      param_2 = param_4;
    }
    else {
      bVar2 = (param_2 & 0x7fffffff) == 0;
      bVar5 = param_1 == 0 && bVar2;
      if (param_1 != 0 || !bVar2) {
        bVar5 = param_3 == 0 && (param_4 & 0x7fffffff) == 0;
      }
      if (!bVar5) {
        if (unaff_r4 == 0) {
          uVar4 = param_2 & 0x80000000;
          do {
            uVar1 = param_1 & 0x80000000;
            param_1 = param_1 << 1;
            param_2 = param_2 * 2 + (uint)(uVar1 != 0);
          } while ((param_2 & 0x100000) == 0);
          param_2 = param_2 | uVar4;
          if (uVar3 != 0) {
            return CONCAT44(param_2,param_1);
          }
        }
        do {
          uVar3 = param_3 & 0x80000000;
          param_3 = param_3 << 1;
          param_4 = param_4 * 2 + (uint)(uVar3 != 0);
        } while ((param_4 & 0x100000) == 0);
        return CONCAT44(param_2,param_1);
      }
      if (param_1 != 0 || (param_2 & 0x7fffffff) != 0) goto LAB_0801a4cc;
      if (param_3 != 0 || (param_4 & 0x7fffffff) != 0) goto LAB_0801a490;
    }
  }
  return CONCAT44(param_2,param_1) | 0x7ff8000000000000;
}



// ---- FUN_0801a6bc @ 0801a6bc

uint FUN_0801a6bc(uint param_1,uint param_2)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint in_r12;
  bool bVar4;
  bool bVar5;
  
  uVar2 = param_2 * 2;
  bVar5 = uVar2 < 0x70000000;
  uVar3 = uVar2 + 0x90000000;
  uVar1 = uVar3;
  if (!bVar5) {
    in_r12 = uVar2 + 0x8fe00000;
    uVar1 = in_r12;
  }
  bVar4 = uVar1 == 0;
  if (!bVar5 && uVar3 >= 0x200000) {
    bVar4 = in_r12 == 0x1fc00000;
  }
  if (((bVar5 || uVar3 < 0x200000) || 0x1fc00000 < in_r12) || bVar4) {
    if ((param_2 & 0x40000000) != 0) {
      if (((int)uVar2 >> 0x15 == -1) && (param_1 != 0 || (param_2 & 0xfffff) != 0)) {
        return 0x7fc00000;
      }
      return param_2 & 0x80000000 | 0x7f800000;
    }
    if ((int)uVar3 < -0x2e00000) {
      return param_2 & 0x80000000;
    }
    uVar2 = 0x18 - (uVar2 + 0x92e00000 >> 0x15);
    uVar1 = param_1 >> (uVar2 & 0xff);
    if (param_1 << (0x20 - uVar2 & 0xff) != 0) {
      uVar1 = uVar1 | 1;
    }
    uVar3 = param_2 & 0x1fffff | 0x100000;
    param_1 = uVar1 | uVar3 << (0x20 - uVar2 & 0xff);
    uVar3 = (uVar3 >> (uVar2 & 0xff)) << 1;
  }
  uVar1 = (param_2 & 0x80000000 | param_1 >> 0x1d) + uVar3 * 4 + (uint)(0x7fffffff < param_1 * 8);
  if (param_1 * 8 == 0x80000000) {
    uVar1 = uVar1 & 0xfffffffe;
  }
  return uVar1;
}



// ---- FUN_0801e030 @ 0801e030

void FUN_0801e030(void)

{
  dword dVar1;
  dword dVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  uint uVar6;
  
  iVar3 = FUN_08013f50();
  iVar4 = FUN_080178b4();
  if ((iVar3 == 0) && (iVar4 == 0)) {
    return;
  }
  FUN_08000288();
  FUN_080178c0(0x20000000);
  uVar6 = 0;
  do {
    if ((iVar3 >> (uVar6 & 0xff)) << 0x1f < 0) {
      uVar5 = FUN_08001974(uVar6);
      FUN_0801795c(uVar6,uVar5);
    }
    uVar6 = uVar6 + 1;
  } while (uVar6 != 0x10);
  FUN_08001974(0);
  FUN_0801799c();
  FUN_08000294();
  dVar1 = TIM10_CNT;
  uVar6 = 0;
  do {
    do {
      if (uVar6 == 0x348) {
        return;
      }
      dVar2 = TIM10_CNT;
    } while ((dVar2 - ((dVar1 & 0xffff) + uVar6 & 0xffff) & 0xffff) < 0x54);
    uVar6 = uVar6 + 0x54 & 0xffff;
  } while( true );
}


