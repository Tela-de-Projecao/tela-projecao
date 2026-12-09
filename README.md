# TELA DE PROJEÇÃO

# Controle Automatizado de Tela de Projeção

## Sobre o projeto

Este projeto consiste no desenvolvimento de um sistema para automatizar o controle de abertura e fechamento de telas de projeção utilizadas em salas de aula.

A ideia surgiu da dificuldade que muitos professores enfrentam ao utilizar telas de projeção com acionamento manual. Muitas vezes, o interruptor fica distante da mesa ou o controle remoto está sem bateria, fazendo com que o professor precise interromper a aula para abrir ou fechar a tela.

Para resolver esse problema, o sistema permitirá controlar a tela por meio de botões, sem a necessidade de sair da mesa. Além disso, será possível acompanhar o estado atual da tela, tornando o processo mais simples e evitando acionamentos incorretos.

## Como funciona?

O sistema contará com dois comandos principais:

- **SUBIR:** inicia o recolhimento da tela.
- **DESCER:** inicia a abertura da tela.

Durante o funcionamento, o sistema acompanhará a posição da tela e apresentará seu estado atual, que poderá ser:

- `ABERTA` — quando a tela estiver totalmente aberta.
- `FECHADA` — quando a tela estiver totalmente recolhida.
- `EM MOVIMENTO` — enquanto a tela estiver subindo ou descendo.

Também será implementado um intertravamento lógico para impedir que os comandos de subir e descer sejam executados simultaneamente, evitando conflitos no acionamento do motor.

## Componentes utilizados

Os componentes previstos para o desenvolvimento são:

- **Microcontrolador:** responsável pelo processamento e controle do sistema.
- **Botões:** utilizados para enviar os comandos de abertura e fechamento.
- **LEDs ou relés:** utilizados para representar ou realizar o acionamento do motor.
- **Display LCD:** responsável por apresentar o estado atual da tela.
- **Sensor ultrassônico HC-SR04 (opcional):** utilizado para identificar a posição da tela.
- **Microswitch (opcional):** utilizado como sensor de fim de curso para identificar os limites de movimentação.
- **Potenciômetro (simulação):** poderá representar a posição da tela durante os testes.

## Regras de funcionamento

O sistema deverá respeitar algumas regras para garantir seu funcionamento correto:

1. Os comandos `SUBIR` e `DESCER` nunca poderão ser acionados simultaneamente.
2. O sistema deverá identificar e apresentar o estado atual da tela.
3. Durante a movimentação, deverá indicar o estado `EM MOVIMENTO`.
4. Ao atingir o limite de abertura ou fechamento, o movimento deverá ser interrompido.
5. O estado atualizado deverá ser disponibilizado no display LCD e na telemetria AWS.

## Comunicação e monitoramento

Além do controle local, o projeto contará com integração à AWS para envio das informações de funcionamento do sistema por meio de telemetria.

Como funcionalidade adicional, será possível integrar uma IHM (Interface Homem-Máquina), permitindo enviar os comandos `SUBIR` e `DESCER` e acompanhar o status da tela remotamente.


## Objetivo final

O resultado esperado é um sistema simples e funcional que permita ao professor controlar a tela de projeção diretamente de sua mesa, sem precisar interromper a explicação ou se deslocar até um interruptor.

Dessa forma, o projeto busca facilitar o cotidiano dos professores, reduzir interrupções durante as aulas e tornar o uso dos equipamentos de projeção mais prático e eficiente.
