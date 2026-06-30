clc
clear

%% Cargar datos del experimento

load MuestreoCarga.txt


datos=MuestreoCarga;
t=datos(:,1);

ts=t(2);
Vin=datos(:,2);
%ThetaRad=datos(:,3);  % si el angulo esta en radianes

%ThetaRad=datos(:,3)*(2*pi/2048); % Con el encoder de 2048 ppr
ThetaRad=datos(:,3)*(2*pi/8400); % Con el encoder de 8400 ppr

figure(1)
subplot(2,1,1)
plot(t,Vin,'k','linewidth',2)
legend({'$V_{in}$'},'interpreter','latex','fontsize',14)
legend boxoff
ylabel('[V]')

subplot(2,1,2)
plot(t,ThetaRad*180/pi,'r','linewidth',2)
legend({'$\theta$'},'interpreter','latex','fontsize',14)
legend boxoff
ylabel('[deg]')

xlabel({'$t$ [s]'},'interpreter','latex','fontsize',14)

%% Toolbox identificación

data=iddata(ThetaRad,Vin,ts)
% %ident%version anterior
systemIdentification


%% Modelo identificado

Num=tf1.num
Den=tf1.den

GI=tf(Num,Den)
figure(3)
pzmap(GI)
figure(4)
step(GI)

