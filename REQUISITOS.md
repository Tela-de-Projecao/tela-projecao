# Tela de Projeção 

## Regras de Negócio, Requisitos Funcionais & Não Funcionais

### Regras de Negócio: 
1. Operação Local Autônoma: 
O módulo deve executar sua lógica de automação e controle local (via sensores e botão físico) mesmo quando não houver conexão ativa com a IHM Central (grupo 3) ou com a nuvem AWS.

2. Estruturação da Telemetria:
Todo pacote enviado ao AWS IoT Core deve seguir o padrão de tópico “senai134/<modulo>/telemetria” e conter obrigatoriamente a identificação do dispositivo, as leituras atuais, o estado do equipamento.

3. Validação de Expediente:
Caso o módulo utilize a integração com a WorldTimeAPI, os logs de auditoria e regras automáticas devem validar o horário sincronizado para identificar acionamentos fora do período letivo.

4. Intertravamento Lógico:
O sistema é proibido de acionar os comandos “Subir” e “Descer” simultaneamente, evitando curto-circuito ou travamento mecânico do motor.

5. Rastreamento de Estado:
O sistema deve atualizar e informar continuamente o estado real ou simulado da tela (ABERTA, FECHADA ou EM MOVIMENTO) no display LCD e na telemetria AWS.

6. Interromper o acionamento:
Ao atingir o limite superior ou inferior (detectado pelo sensor ultrassônico/microswitch ou simulação), o sistema deve interromper o acionamento do motor automaticamente.

### Requisitos Funcionais:
1. Leitura de sensores: 
O sistema deve realizar a leitura periódica de pelo menos duas grandezas físicas (reais ou simuladas por potenciômetro/botão, conforme o briefing).

2. LEDs:
O sistema deve acionar pelo menos dois LEDs indicadores para sinalizar estados operacionais distintos (ex.: conexão ativa, alerta ou atuador ligado).

3. Interação via Botão:
O sistema deve responder ao acionamento de um botão físico para executar uma ação útil (ex.: alternar telas do LCD, acionamento manual ou envio imediato de dados).

4. Exibir no LCD:
O sistema deve exibir em tempo real no display LCD os valores lidos pelos sensores, o estado atual do equipamento e o status da conexão com a AWS. 

5. Conexão Wi-Fi e MQTT:
O microcontrolador (ESP32) deve estabelecer conexão com uma rede Wi-Fi local e autenticar-se no broker MQTT da AWS IoT Core. 

6. Publicação de Telemetria: 
O sistema deve publicar mensagens via protocolo MQTT contendo os dados dos sensores, o status do equipamento e o timestamp da leitura. 

7. Persistência em Banco de Dados:
O sistema em nuvem (AWS IoT Rule) deve interceptar os pacotes MQTT recebidos e gravá-los automaticamente em uma tabela no Amazon DynamoDB. 

8. Funcionamento da Tela de Projeção:
O sistema deve acionar o movimento de subida ou descida da tela (simulado por LEDs) garantindo o intertravamento lógico (nunca acionar ambos simultaneamente) e atualizando o status (ABERTO, FECHADO, EM MOVIMENTO).

9. Integração Local com IHM Central:
O módulo deve trocar mensagens via rede local (MQTT ou HTTP) com o Grupo 3 (IHM Central) para receber comandos remotos e enviar seu status operacional atualizado.

10. Auditoria em Servidor Linux:
O sistema deve enviar e registrar logs de eventos críticos e de auditoria em um servidor Linux na rede. 

11. Consumo de API Externa:
O sistema deve consultar uma API externa via internet e utilizar pelo menos um dado retornado na lógica de automação, no LCD ou na telemetria. 

12. Sincronização via Shadow:
O sistema deve sincronizar seu estado e parâmetros configuráveis com o AWS IoT Device Shadow, permitindo alterações remotas pelo console AWS. 

13. Comandos Remotos via AWS:
O módulo deve assinar um tópico de comandos na AWS, executar a ação solicitada na placa e publicar uma confirmação no tópico. 

### Requisitos Não Funcionais:
1. Segurança de credenciais: 
O sistema não deve expor chaves principais, certificados digitais ou senhas de redes (Wi-Fi/Linux) no repositório GitHub, mantendo esses arquivos bloqueados via .gitignore.

2. Autenticação Mútua na Nuvem:
Toda comunicação MQTT entre o ESP32 e o AWS IoT Core deve ser criptografada e autenticada por meio de certificados X.509 individuais.

3. Latência de Telemetria: 
As mensagens de telemetria publicadas pelo ESP32 devem chegar ao AWS IoT Core em menos de 2 segundos em pelo menos 95% dos envios.

4. Resiliência e Fallback Local:
Em caso de queda de Wi-Fi, falha na API externa ou indisponibilidade da IHM Central, o módulo deve exibir um aviso no LCD e manter a operação local de segurança funcionando.

5. Legibilidade da Interface Local:
As informações exibidas no display LCD devem ser organizadas de forma clara e sem cortes de texto, permitindo leitura imediata do status dos sensores e da conexão AWS.

6. Modularidade e Padrão de Código: 
O código-fonte em C++ deve ser estruturado em funções pequenas, com nomenclatura semântica e logs via Serial formatados com quebra de linha.

7. Portabilidade de Ambiente: 
O projeto deve ser gerenciado via PlatformIO, declarando todas as dependências externas no arquivo platformio.ini para garantir compilação reprodutível.

8. Viabilidade Econômica: 
A solução deve operar utilizando microcontroladores de baixo custo, APIs públicas gratuitas e recursos dentro da cota do AWS Academy.