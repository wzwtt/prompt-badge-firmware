#include "ch32fun.h"
#include "fsusb.h"
#include <stdio.h>
#define W(p,b) funDigitalWrite(p,!!(b))
#define R(p) funDigitalRead(p)
#define wait() Delay_Us(5)
static int s,d;
static void bus(int h){
 s=h?PB10:PB6; d=h?PB11:PB7;
 W(s,1); W(d,1);
 funPinMode(s,GPIO_CFGLR_OUT_10Mhz_OD);funPinMode(d,GPIO_CFGLR_OUT_10Mhz_OD);
}
static int send(int v){
 for(int m=128;m;m>>=1){W(d,v&m);wait();W(s,1);wait();W(s,0);}
 W(d,1);wait();W(s,1);wait();int ack=!R(d);W(s,0);return ack;
}
static int tx(int cmd,unsigned char *ram){
 W(d,1);W(s,1);wait();
 if(!R(d))for(int i=0;i<9;i++){W(s,0);wait();W(s,1);wait();}
 W(d,0);wait();W(s,0);
 int ok=send(0xe0)&&send(cmd);
 if(ram)for(int i=0;i<16&&ok;i++)ok=send(ram[i]);
 W(d,0);wait();W(s,1);wait();W(d,1);wait();return ok;
}
static int spi(int v){
 int a=0;
 for(int m=128;m;m>>=1){W(PA7,v&m);Delay_Us(1);W(PA5,1);a=a*2+!!R(PA6);Delay_Us(1);W(PA5,0);}
 return a;
}
static int reg(int addr,int v){
 W(PA4,0);spi(addr);int a=spi(v);W(PA4,1);return a;
}
static int axis(int n){int a=reg(0xa8+n,0);return (int16_t)(a+256*reg(0xa9+n,0));}
static unsigned char frame[2][16];
static int mode,level=3,imu,mask,offset;
static char text[65]="HELLO WORLD";
static int len=11;
static void pixel(int x,int y){
 if((unsigned)x<32&&(unsigned)y<8)frame[x/16][2*y+((x/8)&1)]|=1<<(x&7);
}
// 3 by 5 glyphs, top row first
static const unsigned short font[]={
 0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf,
 0x2bed,0x6bae,0x7927,0x6b6e,0x79e7,0x79e4,0x796f,0x5bed,0x7497,0x124e,
 0x5bad,0x4927,0x5fed,0x5ffd,0x7b6f,0x7be4,0x7b7f,0x6bad,0x79cf,0x7492,
 0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7};
static void draw(int tick){
 for(int i=0;i<16;i++)frame[0][i]=frame[1][i]=0;
 if(mode==0){
 for(int i=0;i<7;i++)pixel(9+(i<4?i:6-i),i);
 if((tick/10)%2==0)for(int x=15;x<23;x++)pixel(x,6);
 }else if(mode==1){
 for(int j=0;j<len;j++){
 int c=text[j],g=c>='A'&&c<='Z'?font[c-'A'+10]:c>='0'&&c<='9'?font[c-'0']:c=='!'?0x2490:c=='-'?448:c=='.'?2:c==' '?0:0x72c2;
 for(int i=0;i<15;i++)if(g&(1<<(14-i)))pixel(32-offset+4*j+i%3,1+i/3);
 }offset=(offset+1)%(32+4*len);
 }else if(mode==2&&imu){
 int x=15+axis(0)/1100,y=3+axis(2)/4600;
 for(int i=-1;i<=1;i++){pixel(x+i,y);pixel(x,y+i);}
 }else pixel(tick%32,(tick/32)%8);
}
static char line[65];static int n,bad;
void HandleUSBInput(int count,uint8_t *data){
 for(int i=0;i<count;i++){
 int c=data[i];
 if(c==10||c==13){
 if(bad)printf("ERR LENGTH\r\n");
 else if(n){
 if(n==1&&line[0]=='?')printf("IMU=%02x DISPLAY=%d MODE=%d LEVEL=%d\r\n",imu,mask,mode,level);
 else if(n==2&&line[0]=='/'&&line[1]>='0'&&line[1]<='3')mode=line[1]-'0';
 else if(n==2&&line[0]=='+'&&line[1]>='0'&&line[1]<='9')level=line[1]-'0';
 else{len=n;for(int j=0;j<n;j++)text[j]=line[j];mode=1;offset=0;}
 }n=bad=0;
 }else if(n<64&&c>=32&&c<=126)line[n++]=c>='a'&&c<='z'?c-32:c;
 else bad=1;
 }
}
int main(void){
 SystemInit();funGpioInitAll();
 W(PA0,1);funPinMode(PA0,GPIO_CFGLR_IN_PUPD);
 W(PA4,1);funPinMode(PA4,GPIO_CFGLR_OUT_10Mhz_PP);
 funPinMode(PA5,GPIO_CFGLR_OUT_10Mhz_PP);W(PA5,0);
 funPinMode(PA7,GPIO_CFGLR_OUT_10Mhz_PP);funPinMode(PA6,GPIO_CFGLR_IN_FLOAT);
 Delay_Ms(50);
 for(int h=0;h<2;h++){bus(h);tx(0x80,0);tx(0x20,0);}
 imu=reg(0x8f,0);if(imu==0x6a){reg(0x12,0x44);reg(0x10,0x30);}else imu=0;
 USBFSSetup();
 int hold=0,manual=0,on=0,tick=0,prev=-1;
 for(;;){
 poll_input();
 if(!R(PA0)){if(hold<25&&++hold==25){if(!USBFSCTX.USBFS_DevConfig)manual=!manual;else level=(level+2)%10;}}
 else{if(hold>=2&&hold<25)mode=(mode+1)%4;hold=0;}
 if(USBFSCTX.USBFS_DevConfig)manual=0;
 int enable=(manual||USBFSCTX.USBFS_DevConfig)&&!(USBFSCTX.USBFS_DevSleepStatus&2);
 if(enable){
 draw(tick);mask=0;
 for(int h=0;h<2;h++){bus(h);
 if(!on||tick%50==0)tx(0x21,0);
 if(!on||level!=prev||tick%50==0)tx(0xe0+(manual?1:level),0);
 if(tx(0,frame[h])&&tx(0x81,0))mask|=1<<h;
 }prev=level;tick=(tick+1)%25600;
 }else if(on){for(int h=0;h<2;h++){bus(h);tx(0x80,0);tx(0x20,0);}}
 on=enable;Delay_Ms(35);
 }
}
