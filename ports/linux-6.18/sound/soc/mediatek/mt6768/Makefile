ccflags-y += -I$(src)/common_vendor -I$(src)/vendor_headers -I$(srctree)/sound/soc/mediatek/common

obj-$(CONFIG_SND_SOC_MT6768) += common_vendor/

snd-soc-mt6768-afe-y := mt6768-afe-pcm.o mt6768-afe-clk.o \
	mt6768-afe-control.o mt6768-afe-gpio.o mt6768-dai-adda.o \
	mt6768-dai-hostless.o mt6768-dai-hw-gain.o mt6768-dai-i2s.o \
	mt6768-dai-pcm.o mt6768-dai-tdm.o mt6768-misc-control.o
obj-$(CONFIG_SND_SOC_MT6768) += snd-soc-mt6768-afe.o
obj-$(CONFIG_SND_SOC_MT6768_MT6358) += mt6768-mt6358.o
