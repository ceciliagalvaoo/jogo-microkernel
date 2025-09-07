// src/kernel.c
// Kernel com jogo "Adivinha o Numero" (com scroll e vidas visíveis)

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

/* ---------------- Primitivas de E/S ---------------- */
static inline void outb(u16 port, u8 val){ __asm__ __volatile__("outb %0,%1"::"a"(val),"Nd"(port)); }
static inline u8 inb(u16 port){ u8 ret; __asm__ __volatile__("inb %1,%0":"=a"(ret):"Nd"(port)); return ret; }

/* ---------------- VGA texto ---------------- */
static volatile u16* const VGA=(u16*)0xB8000;
static u8 vga_color=0x07;
static int cur_row=0,cur_col=0;

static void vga_scroll(){
  for(int i=0;i<24*80;i++) VGA[i]=VGA[i+80];
  for(int i=24*80;i<25*80;i++) VGA[i]=(vga_color<<8)|' ';
  cur_row=24; cur_col=0;
}
static void vga_putc(char c){
  if(c=='\n'){ cur_row++; cur_col=0; }
  else if(c=='\r'){ cur_col=0; }
  else if(c=='\t'){ cur_col=((cur_col+8)/8)*8; }
  else if(c=='\b'){
    if(cur_col>0){ cur_col--; VGA[cur_row*80+cur_col]=(vga_color<<8)|' '; }
  } else {
    VGA[cur_row*80+cur_col]=(vga_color<<8)|(u8)c;
    cur_col++;
    if(cur_col>=80){ cur_col=0; cur_row++; }
  }
  if(cur_row>=25) vga_scroll();
}
static void vga_print(const char* s){ while(*s) vga_putc(*s++); }
static void vga_print_uint(unsigned x){
  char buf[12]; int i=0;
  if(x==0){ vga_putc('0'); return; }
  while(x){ buf[i++]='0'+(x%10); x/=10; }
  while(i--) vga_putc(buf[i]);
}
static void vga_clear(){ for(int i=0;i<25*80;i++) VGA[i]=(vga_color<<8)|' '; cur_row=0; cur_col=0; }

/* ---------------- IDT ---------------- */
struct __attribute__((packed)) idt_entry{ u16 off_lo,sel; u8 zero,type; u16 off_hi; };
struct __attribute__((packed)) idt_ptr{ u16 limit; u32 base; };
static struct idt_entry IDT[256]; extern void irq1_stub(void);
static void idt_set_gate(int n,u32 h){ IDT[n].off_lo=h&0xFFFF; IDT[n].sel=0x08; IDT[n].zero=0; IDT[n].type=0x8E; IDT[n].off_hi=(h>>16)&0xFFFF; }
static void lidt(void* b,u16 s){ struct idt_ptr p={s-1,(u32)b}; __asm__ __volatile__("lidt (%0)"::"r"(&p)); }

/* ---------------- PIC ---------------- */
static void pic_remap(){
  outb(0x20,0x11); outb(0xA0,0x11);
  outb(0x21,0x20); outb(0xA1,0x28);
  outb(0x21,0x04); outb(0xA1,0x02);
  outb(0x21,0x01); outb(0xA1,0x01);
  outb(0x21,0xFD); outb(0xA1,0xFF);
}

/* ---------------- Teclado ---------------- */
#define KBD_BUF_SIZE 128
static volatile char kbd_buf[KBD_BUF_SIZE]; static volatile int kbd_h=0,kbd_t=0;
static const char scancode3[128]={0,27,'1','2','3','4','5','6','7','8','9','0','-','=', '\b',
  '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',0,
  'a','s','d','f','g','h','j','k','l',';','\'','`',0,'\\',
  'z','x','c','v','b','n','m',',','.','/',0,'*',0,' '};
void keyboard_isr(void){ u8 sc=inb(0x60); if(sc&0x80) return; char ch=(sc<128)?scancode3[sc]:0; if(!ch) return;
  int nxt=(kbd_h+1)%KBD_BUF_SIZE; if(nxt!=kbd_t){ kbd_buf[kbd_h]=ch; kbd_h=nxt; } }
static char kbd_getch(){ while(kbd_h==kbd_t){ __asm__ __volatile__("hlt"); } char c=kbd_buf[kbd_t]; kbd_t=(kbd_t+1)%KBD_BUF_SIZE; return c; }

/* ---------------- Util ---------------- */
static int read_int(){ char buf[12]; int n=0; while(1){ char c=kbd_getch(); if(c==27) return -1;
  if(c=='\n'||c=='\r'){ if(n==0) return -1; int val=0; for(int i=0;i<n;i++) val=val*10+(buf[i]-'0'); return val; }
  if(c=='\b'){ if(n>0){ n--; vga_putc('\b'); } continue; }
  if(c>='0'&&c<='9'&&n<10){ buf[n++]=c; vga_putc(c); } } }

/* ---------------- RNG ---------------- */
static inline u32 rdtsc(void){ u32 lo,hi; __asm__ __volatile__("rdtsc":"=a"(lo),"=d"(hi)); return (hi<<16)^lo; }
static u32 lcg_state=1; static void srand32(u32 s){ if(!s) s=1; lcg_state=s; }
static u32 rand32(){ lcg_state=1664525u*lcg_state+1013904223u; return lcg_state; }
static int rand_between(int a,int b){ u32 r=rand32(); return a+(int)(r%(u32)(b-a+1)); }

/* ---------------- Jogo ---------------- */
static void adivinha_numero(int max,int lives){
  vga_clear();
  vga_print("=== Adivinha o Numero ===\n");
  vga_print("Range: 1 a "); vga_print_uint(max);
  vga_print(" | Vidas: "); vga_print_uint(lives);
  vga_print("\nESC para voltar\nPressione tecla p/ semear...\n");
  (void)kbd_getch(); srand32(rdtsc());
  int target=rand_between(1,max), tent=0;
  int guesses[64], gcount=0;

  while(lives>0){
    vga_print("\nSeu palpite: ");
    int g=read_int();
    if(g<0){ vga_print("\nSaindo...\n"); return; }
    tent++; lives--;

    guesses[gcount++]=g;
    if(g<1||g>max){ vga_print("  (fora do range)\n"); continue; }

    if(g<target){ vga_print("  Maior!\n"); }
    else if(g>target){ vga_print("  Menor!\n"); }
    else {
      vga_print("\nAcertou! Numero: "); vga_print_uint(target);
      vga_print(" | Tentativas: "); vga_print_uint((unsigned)tent);
      vga_print("\nPressione ESC para voltar...\n"); while(kbd_getch()!=27){}; return;
    }

    vga_print("  Historico: ");
    for(int i=0;i<gcount;i++){ vga_print_uint(guesses[i]); vga_putc(' '); }
    vga_print(" | Vidas restantes: "); vga_print_uint((unsigned)lives); vga_putc('\n');
  }

  vga_print("\n\nGame Over! Numero era: "); vga_print_uint(target);
  vga_print("\nPressione ESC para voltar...\n"); while(kbd_getch()!=27){}
}

/* ---------------- Kernel main ---------------- */
static void idt_init_only_irq1(){ for(int i=0;i<256;i++) IDT[i]=(struct idt_entry){0}; idt_set_gate(0x21,(u32)irq1_stub); lidt(IDT,sizeof(IDT)); }
void kernel_main(void){
  vga_clear(); vga_print("Kernel em 32-bit iniciado!\n");
  pic_remap(); idt_init_only_irq1(); __asm__ __volatile__("sti");

  while(1){
    vga_print("\n=== Menu ===\n");
    vga_print("[1] Adivinha Facil (1..100, 10 vidas)\n");
    vga_print("[2] Adivinha Dificil (1..1000, 15 vidas)\n");
    vga_print("[Q] Encerrar\nEscolha: ");
    char ch=kbd_getch(); vga_putc(ch); vga_putc('\n');
    if(ch=='1'){ adivinha_numero(100,10); }
    else if(ch=='2'){ adivinha_numero(1000,15); }
    else if(ch=='q'||ch=='Q'||ch==27){ vga_print("Halt...\n"); break; }
  }
  __asm__ __volatile__("cli; hlt");
}
