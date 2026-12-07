#!/usr/bin/env python3
"""Flatten a CMSIS SVD file into CSVs that ApplySymbols.java can import.

  regs.csv : name,address,size_bits
  irqs.csv : irq_number,name
"""
import sys
import xml.etree.ElementTree as ET


# STM32F401 vector table (RM0368 table 38); the SVD lacks DMA/USART/TIM4/TIM5 entries
F401_IRQS = {
    0: 'WWDG', 1: 'PVD', 2: 'TAMP_STAMP', 3: 'RTC_WKUP', 4: 'FLASH', 5: 'RCC',
    6: 'EXTI0', 7: 'EXTI1', 8: 'EXTI2', 9: 'EXTI3', 10: 'EXTI4',
    **{11 + i: f'DMA1_Stream{i}' for i in range(7)},
    18: 'ADC', 23: 'EXTI9_5', 24: 'TIM1_BRK_TIM9', 25: 'TIM1_UP_TIM10',
    26: 'TIM1_TRG_COM_TIM11', 27: 'TIM1_CC', 28: 'TIM2', 29: 'TIM3', 30: 'TIM4',
    31: 'I2C1_EV', 32: 'I2C1_ER', 33: 'I2C2_EV', 34: 'I2C2_ER', 35: 'SPI1',
    36: 'SPI2', 37: 'USART1', 38: 'USART2', 40: 'EXTI15_10', 41: 'RTC_Alarm',
    42: 'OTG_FS_WKUP', 47: 'DMA1_Stream7', 49: 'SDIO', 50: 'TIM5', 51: 'SPI3',
    **{56 + i: f'DMA2_Stream{i}' for i in range(5)}, 67: 'OTG_FS',
    68: 'DMA2_Stream5', 69: 'DMA2_Stream6', 70: 'DMA2_Stream7', 71: 'USART6',
    72: 'I2C3_EV', 73: 'I2C3_ER', 81: 'FPU', 84: 'SPI4',
}


def num(s):
    s = s.strip().lower()
    return int(s, 16) if s.startswith('0x') else int(s)


def main(svd, outdir):
    root = ET.parse(svd).getroot()
    periphs = {p.findtext('name'): p for p in root.iter('peripheral')}
    regs, irqs = [], dict(F401_IRQS)
    for name, p in periphs.items():
        base = num(p.findtext('baseAddress'))
        src = p
        if p.get('derivedFrom'):
            src = periphs[p.get('derivedFrom')]
        for irq in p.findall('interrupt'):
            irqs[int(irq.findtext('value'))] = irq.findtext('name')
        regs_el = src.find('registers')
        if regs_el is None:
            continue
        for r in regs_el.iter('register'):
            off = num(r.findtext('addressOffset'))
            size = num(r.findtext('size') or src.findtext('size') or '32')
            dim = r.findtext('dim')
            rname = r.findtext('name')
            if dim:
                inc = num(r.findtext('dimIncrement'))
                idx = (r.findtext('dimIndex') or '').split(',')
                for i in range(num(dim)):
                    sfx = idx[i] if i < len(idx) and idx[i] else str(i)
                    regs.append((f'{name}_{rname.replace("%s", sfx)}', base + off + i * inc, size))
            else:
                regs.append((f'{name}_{rname}', base + off, size))
    with open(f'{outdir}/regs.csv', 'w') as f:
        for n, a, s in sorted(regs, key=lambda x: x[1]):
            f.write(f'{n},0x{a:08X},{s}\n')
    with open(f'{outdir}/irqs.csv', 'w') as f:
        for k in sorted(irqs):
            f.write(f'{k},{irqs[k]}\n')
    print(f'{len(regs)} registers, {len(irqs)} irqs')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else '.')
