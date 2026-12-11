

# TELA DE PROJEÇÃO

# Controle Automatizado de Tela de Projeção

## Sobre o projeto

Este projeto consiste no desenvolvimento de um sistema para automatizar o controle de abertura e fechamento de telas de projeção utilizadas em salas de aula.

A ideia surgiu da dificuldade que muitos professores enfrentam ao utilizar telas de projeção com acionamento manual. Muitas vezes, o interruptor fica distante da mesa ou o controle remoto está sem bateria, fazendo com que o professor precise interromper a aula para abrir ou fechar a tela, assim interrompendo o fluxo da aula.

Para resolver esse problema, o sistema permitirá controlar a tela por meio de botões, sem a necessidade de sair da mesa. Além disso, será possível acompanhar o estado atual da tela, tornando o processo mais simples e evitando acionamentos incorretos.

## Como funciona?

O sistema contará com três comandos principais:

- **SUBIR:** inicia o recolhimento da tela.
- **DESCER:** inicia a abertura da tela.
- **PARAR:** Para parar a subida ou descida no ponto que desejar

Mas também sendo possível comandar via o MQTT, com os comandos 
-`Subir`
-`Descer`
-`Parar`.

## Componentes utilizados

Os componentes usados para o desenvolvimento são:

- **Microcontrolador:** responsável pelo processamento e controle do sistema.
- **Botões:** utilizados para enviar os comandos de abertura e fechamento.
- **LEDs:** utilizados para representar ou realizar o acionamento do motor.
- **Display LCD:** responsável por apresentar o estado atual da tela.
- **Receptor:** Copia o sinal do controle da tela
- **Transmissor:** Transmite o sinal copiado assim agindo como um controle

## Regras de funcionamento

O sistema deverá respeitar algumas regras para garantir seu funcionamento correto:

1. O sistema deverá identificar e apresentar o estado atual da tela.
2. Durante a movimentação, deverá indicar o estado, se está subindo ou descendo e se já concluiu ou não.
3. Ao atingir o limite de abertura ou fechamento, o movimento deverá ser interrompido.
4. O estado atualizado deverá ser disponibilizado no display LCD e na telemetria AWS.

## Comunicação e monitoramento

Além do controle local, o projeto contará com integração à AWS para envio das informações de funcionamento do sistema por meio de telemetria.

## Objetivo final

O resultado esperado é um sistema simples e funcional que permita ao professor controlar a tela de projeção diretamente de sua mesa, sem precisar interromper a explicação ou se deslocar até um interruptor.

Dessa forma, o projeto busca facilitar o cotidiano dos professores, reduzir interrupções durante as aulas e tornar o uso dos equipamentos de projeção mais prático e eficiente.


## RESULTADO FINAL:

https://github.com/user-attachments/assets/80546fe2-3d66-4b13-9e43-6516dadd832d

## DOCUMENTAÇÃO: https://encurtador.com.br/hcTH
