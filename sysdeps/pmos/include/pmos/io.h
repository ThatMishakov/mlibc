#ifndef IO_H
#define IO_H
#include <stdint.h>

#if defined(__x86_64__) || defined(__i386__) 
#define PLATFORM_HAS_IO 1

uint8_t io_in8(uint16_t port);
void io_out8(uint16_t port, uint8_t data);

uint16_t io_in16(uint16_t port);
void io_out16(uint16_t port, uint16_t data);

uint32_t io_in32(uint16_t port);
void io_out32(uint16_t port, uint32_t data);
#endif

#if defined(__x86_64__) || defined(__i386__)

inline uint32_t mmio_readl(uint32_t *ptr)
{
    uint32_t data;
    asm volatile ("movl %1, %k0" : "=r"(data) : "o"(*ptr) : "memory");
    return data;
}
inline uint16_t mmio_readh(uint16_t *ptr)
{
    uint16_t data;
    asm volatile ("movw %1, %w0" : "=r"(data) : "o"(*ptr) : "memory");
    return data;
}
inline uint8_t mmio_readb(uint8_t *ptr)
{
    uint8_t data;
    asm volatile ("movb %1, %b0" : "=r"(data) : "o"(*ptr) : "memory");
    return data;
}

inline void mmio_writel(uint32_t *ptr, uint32_t data)
{
    asm volatile("movl %k0, %1" :: "ri"(data), "o"(*ptr) : "memory");
}

inline void mmio_writeh(uint16_t *ptr, uint16_t data)
{
    asm volatile("movw %w0, %1" :: "ri"(data), "o"(*ptr) : "memory");
}

inline void mmio_writeb(uint8_t *ptr, uint8_t data)
{
    asm volatile("movb %b0, %1" :: "ri"(data), "o"(*ptr) : "memory");
}

// AMD fun stuff: IO accesses must be through *ax register
inline uint32_t pci_mmio_readl(uint32_t *ptr)
{
    uint32_t data;
    asm volatile ("movl %1, %k0" : "=a"(data) : "o"(*ptr) : "memory");
    return data;
}

inline void pci_mmio_writeb(uint8_t *ptr, uint8_t data)
{
    asm volatile("movb %b0, %1" :: "a"(data), "m"(*ptr) : "memory");
}
inline void pci_mmio_writew(uint16_t *ptr, uint16_t data)
{
    asm volatile("movw %w0, %1" :: "a"(data), "m"(*ptr) : "memory");
}
inline void pci_mmio_writel(uint32_t *ptr, uint32_t data)
{
    asm volatile("movl %k0, %1" :: "a"(data), "m"(*ptr) : "memory");
}
#endif

#if defined(__x86_64__)
inline uint64_t mmio_readd(uint64_t *ptr)
{
    uint64_t data;
    asm volatile ("movq %1, %q0" : "=r"(data) : "o"(*ptr) : "memory");
    return data;
}
inline void mmio_writed(uint64_t *ptr, uint64_t data)
{
    asm volatile("movq %q0, %1" :: "r"(data), "o"(*ptr) : "memory");
}
#elif defined(__i386__)
inline uint64_t mmio_readd(uint64_t *ptr)
{
    uint32_t low, high;
    uint32_t * __attribute__((__may_alias__)) ptr32 = (uint32_t *)ptr;
    asm volatile ("movl %2, %k0 \n\t"
                  "movl %3, %k1"
                  : "=&r"(low), "=r"(high)
                  : "o"(*ptr32), "o"(*(ptr32 + 1)) : "memory");
    return ((uint64_t)high << 32) | low;
}
inline void mmio_writed(uint64_t *ptr, uint64_t data)
{
    uint32_t low = data & 0xFFFFFFFF;
    uint32_t high = data >> 32;
    uint32_t * __attribute__((__may_alias__)) ptr32 = (uint32_t *)ptr;
    asm volatile("movl %k0, %2 \n\t"
                 "movl %k1, %3"
                 :: "ri"(low), "ri"(high), "o"(*ptr32), "o"(*(ptr32 + 1)) : "memory");
}
#endif

#if defined(__riscv)
inline uint32_t mmio_readl(uint32_t *ptr)
{
    uint32_t data;
    asm volatile ("lw %0, %1" : "=r"(data) : "o"(*ptr));
    return data;
}
inline uint16_t mmio_readh(uint16_t *ptr)
{
    uint16_t data;
    asm volatile ("lh %0, %1" : "=r"(data) : "o"(*ptr));
    return data;
}
inline uint8_t mmio_readb(uint8_t *ptr)
{
    uint8_t data;
    asm volatile ("lb %0, %1" : "=r"(data) : "o"(*ptr));
    return data;
}
inline uint64_t mmio_readd(uint64_t *ptr)
{
    uint64_t data;
    asm volatile ("ld %0, %1" : "=r"(data) : "o"(*ptr));
    return data;
}

inline void mmio_writel(uint32_t *ptr, uint32_t data)
{
    asm volatile("sw %0, %1" :: "r"(data), "o"(*ptr));
}
inline void mmio_writeh(uint16_t *ptr, uint16_t data)
{
    asm volatile("sh %0, %1" :: "r"(data), "o"(*ptr));
}
inline void mmio_writeb(uint8_t *ptr, uint8_t data)
{
    asm volatile("sb %0, %1" :: "r"(data), "o"(*ptr));
}
inline void mmio_writed(uint64_t *ptr, uint64_t data)
{
    asm volatile("sd %0, %1" :: "r"(data), "o"(*ptr));
}

#define pci_mmio_writeb mmio_writeb
#define pci_mmio_readl mmio_readl
#define pci_mmio_writew mmio_writeh
#define pci_mmio_writel mmio_writel
#endif

#if defined(__loongarch__)

inline void mmio_writeb(uint8_t *ptr, uint8_t data)
{
    asm volatile("st.b %1, %0" : "=m"(*ptr) : "r"(data) : "memory");
}

inline void mmio_writeh(uint16_t *ptr, uint16_t data)
{
    asm volatile("st.h %1, %0" : "=m"(*ptr) : "r"(data) : "memory");
}
inline void mmio_writel(uint32_t *ptr, uint32_t data)
{
    asm volatile("st.w %1, %0" : "=m"(*ptr) : "r"(data) : "memory");
}
inline void mmio_writed(uint64_t *ptr, uint64_t data)
{
    asm volatile("st.d %1, %0" : "=m"(*ptr) : "r"(data) : "memory");
}


inline uint8_t mmio_readb(uint8_t *ptr)
{
    uint8_t data;
    asm volatile ("ld.b %0, %1" : "=r"(data) : "m"(*ptr) : "memory");
    return data;
}
inline uint16_t mmio_readh(uint16_t *ptr)
{
    uint16_t data;
    asm volatile ("ld.h %0, %1" : "=r"(data) : "m"(*ptr) : "memory");
    return data;
}
inline uint32_t mmio_readl(uint32_t *ptr)
{
    uint32_t data;
    asm volatile ("ld.w %0, %1" : "=r"(data) : "m"(*ptr): "memory");
    return data;
}
inline uint64_t mmio_readd(uint64_t *ptr)
{
    uint64_t data;
    asm volatile ("ld.d %0, %1" : "=r"(data) : "m"(*ptr): "memory");
    return data;
}

#define pci_mmio_readl mmio_readl
#define pci_mmio_writeb mmio_writeb
#define pci_mmio_writew mmio_writeh
#define pci_mmio_writel mmio_writel
#elif defined(__aarch64__)
inline void mmio_writeb(uint8_t *ptr, uint8_t data)
{
    asm volatile("strb %w1, %0" : "=m"(*ptr) : "r"(data) : "memory");
}
inline void mmio_writeh(uint16_t *ptr, uint16_t data)
{
    asm volatile("strh %w1, %0" : "=m"(*ptr) : "r"(data) : "memory");
}
inline void mmio_writel(uint32_t *ptr, uint32_t data)
{
    asm volatile("str %w1, %0" : "=m"(*ptr) : "r"(data) : "memory");
}
inline void mmio_writed(uint64_t *ptr, uint64_t data)
{
    asm volatile("str %1, %0" : "=m"(*ptr) : "r"(data) : "memory");
}

inline uint8_t mmio_readb(uint8_t *ptr)
{
    uint8_t data;
    asm volatile ("ldrb %w0, %1" : "=r"(data) : "m"(*ptr) : "memory");
    return data;
}
inline uint16_t mmio_readh(uint16_t *ptr)
{
    uint16_t data;
    asm volatile ("ldrh %w0, %1" : "=r"(data) : "m"(*ptr) : "memory");
    return data;
}
inline uint32_t mmio_readl(uint32_t *ptr)
{
    uint32_t data;
    asm volatile ("ldr %w0, %1" : "=r"(data) : "m"(*ptr): "memory");
    return data;
}
inline uint64_t mmio_readd(uint64_t *ptr)
{
    uint64_t data;
    asm volatile ("ldr %0, %1" : "=r"(data) : "m"(*ptr): "memory");
    return data;
}

#define pci_mmio_readl mmio_readl
#define pci_mmio_writeb mmio_writeb
#define pci_mmio_writew mmio_writeh
#define pci_mmio_writel mmio_writel
#elif defined(__m68k__)

inline void mmio_writeb(uint8_t *ptr, uint8_t data)
{
    asm volatile("move.b %1, %0" : "=m"(*ptr) : "dmi"(data) : "memory");
}
inline void mmio_writeh(uint16_t *ptr, uint16_t data)
{
    asm volatile("move.w %1, %0" : "=m"(*ptr) : "rmi"(data) : "memory");
}
inline void mmio_writel(uint32_t *ptr, uint32_t data)
{
    asm volatile("move.l %1, %0" : "=m"(*ptr) : "rmi"(data) : "memory");
}

inline uint8_t mmio_readb(uint8_t *ptr)
{
    uint8_t data;
    asm volatile("move.b %1, %0" : "=dm"(data) : "m"(*ptr) : "memory");
    return data;
}
inline uint16_t mmio_readh(uint16_t *ptr)
{
    uint16_t data;
    asm volatile("move.w %1, %0" : "=dm"(data) : "m"(*ptr) : "memory");
    return data;
}
inline uint32_t mmio_readl(uint32_t *ptr)
{
    uint32_t data;
    asm volatile("move.l %1, %0" : "=dm"(data) : "m"(*ptr) : "memory");
    return data;
}

inline uint64_t mmio_readd(uint64_t *ptr)
{
    uint32_t * __attribute__((__may_alias__)) ptr32 = (uint32_t *)ptr;
    uint32_t high = mmio_readl(&ptr32[0]);
    uint32_t low  = mmio_readl(&ptr32[1]);
    return ((uint64_t)high << 32) | low;
}
inline void mmio_writed(uint64_t *ptr, uint64_t data)
{
    uint32_t * __attribute__((__may_alias__)) ptr32 = (uint32_t *)ptr;
    mmio_writel(&ptr32[0], data >> 32);
    mmio_writel(&ptr32[1], data & 0xFFFFFFFF);
}

#define pci_mmio_writeb mmio_writeb
inline uint32_t pci_mmio_readl(uint32_t *ptr) { return __builtin_bswap32(mmio_readl(ptr)); }
inline void pci_mmio_writew(uint16_t *ptr, uint16_t data) { mmio_writeh(ptr, __builtin_bswap16(data)); }
inline void pci_mmio_writel(uint32_t *ptr, uint32_t data) { mmio_writel(ptr, __builtin_bswap32(data)); }

#endif

inline void dma_wmb()
{
    #ifdef __aarch64__
    asm volatile("dmb ishst" ::: "memory");
    #elif defined(__riscv)
    asm volatile("fence r, rw" ::: "memory");
    #elif defined(__loongarch__)
    asm volatile("dbar 0" ::: "memory");
    #elif defined(__m68k__)
    asm volatile("nop" ::: "memory");
    #endif
}

inline void dma_rmb()
{
    #ifdef __aarch64__
    asm volatile("dmb ishld" ::: "memory");
    #elif defined(__riscv)
    asm volatile("fence r, rw" ::: "memory");
    #elif defined(__loongarch__)
    asm volatile("dbar 0" ::: "memory");
    #elif defined(__m68k__)
    asm volatile("nop" ::: "memory");
    #endif
}

#endif
