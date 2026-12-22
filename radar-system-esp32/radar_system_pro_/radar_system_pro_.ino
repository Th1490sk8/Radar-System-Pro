#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// Configurações WiFi
const char* ssid = "xxxxxxx";
const char* password = "xxxxxxx";

// Hardware
const int radarServoPin = 13;
const int trigPin = 12;
const int echoPin = 14;

// Variáveis globais
Servo radarServo;
WebServer server(80);

// Timing
unsigned long lastServoMove = 0;
unsigned long lastSensorRead = 0;
const int SERVO_MOVE_DELAY = 15;
const int SENSOR_READ_DELAY = 20;

// Estado do radar
int currentAngle = 90;
int scanDirection = 1;
float currentDistance = 0.0;

// Histórico para sincronização visual
const int HISTORY_SIZE = 180;
float distanceHistory[HISTORY_SIZE];
unsigned long detectionTime[HISTORY_SIZE];
float sweepIntensity[HISTORY_SIZE];

// Função auxiliar para comparar floats
float maxFloat(float a, float b) {
  return (a > b) ? a : b;
}

// Página HTML com gráfico AMPLIADO
const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>Radar System Pro</title>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
        :root {
            --primary: #00ff88;
            --secondary: #00a8ff;
            --accent: #ff2a6d;
            --warning: #ffaa00;
            --bg-dark: #0a0f1c;
            --bg-darker: #050811;
            --panel-bg: rgba(16, 24, 39, 0.95);
            --text-primary: #ffffff;
            --text-secondary: #88aacc;
        }
        
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        
        body { 
            background: var(--bg-darker); 
            color: var(--text-primary); 
            font-family: 'Segoe UI', system-ui, sans-serif;
            overflow: hidden;
            height: 100vh;
            background: 
                radial-gradient(circle at 20% 80%, rgba(0, 168, 255, 0.1) 0%, transparent 50%),
                radial-gradient(circle at 80% 20%, rgba(255, 42, 109, 0.1) 0%, transparent 50%),
                var(--bg-darker);
        }
        
        .container {
            display: grid;
            grid-template-columns: 1fr 320px;
            grid-template-rows: auto 1fr;
            height: 100vh;
            padding: 15px;
            gap: 15px;
        }
        
        .header {
            grid-column: 1 / -1;
            text-align: center;
            padding: 10px 0;
        }
        
        .header h1 {
            font-size: 2.4rem;
            font-weight: 300;
            background: linear-gradient(135deg, var(--primary), var(--secondary));
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
            background-clip: text;
            margin-bottom: 5px;
            letter-spacing: 2px;
        }
        
        .header .subtitle {
            color: var(--text-secondary);
            font-size: 0.9rem;
            font-weight: 300;
            letter-spacing: 3px;
            text-transform: uppercase;
        }
        
        .radar-section {
            position: relative;
            display: flex;
            justify-content: center;
            align-items: center;
            background: rgba(16, 24, 39, 0.3);
            border-radius: 20px;
            border: 1px solid rgba(0, 255, 136, 0.1);
            padding: 10px;
        }
        
        .radar-container {
            position: relative;
            width: 100%;
            height: 100%;
            min-height: 400px;
            display: flex;
            justify-content: center;
            align-items: flex-end;
        }
        
        #radarCanvas {
            width: 100%;
            height: 100%;
            max-height: 500px;
            border-radius: 0 0 400px 400px;
            background: 
                radial-gradient(ellipse at center 0px, var(--bg-dark) 0%, var(--bg-darker) 70%);
            box-shadow: 
                0 0 0 3px rgba(0, 255, 136, 0.4),
                inset 0 0 150px rgba(0, 255, 136, 0.15),
                0 0 80px rgba(0, 255, 136, 0.25);
        }
        
        .info-panel {
            background: var(--panel-bg);
            border-radius: 20px;
            padding: 20px;
            backdrop-filter: blur(20px);
            border: 1px solid rgba(0, 255, 136, 0.2);
            box-shadow: 
                0 8px 32px rgba(0, 0, 0, 0.3),
                inset 0 1px 0 rgba(255, 255, 255, 0.1);
            display: flex;
            flex-direction: column;
            gap: 15px;
        }
        
        .status-grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 12px;
        }
        
        .status-card {
            background: rgba(0, 20, 40, 0.6);
            padding: 15px;
            border-radius: 12px;
            border: 1px solid rgba(0, 255, 136, 0.2);
            text-align: center;
            transition: all 0.3s ease;
        }
        
        .status-card:hover {
            border-color: var(--primary);
            transform: translateY(-2px);
            box-shadow: 0 5px 20px rgba(0, 255, 136, 0.2);
        }
        
        .status-label {
            font-size: 0.7rem;
            color: var(--text-secondary);
            text-transform: uppercase;
            letter-spacing: 1px;
            margin-bottom: 6px;
        }
        
        .status-value {
            font-size: 1.4rem;
            font-weight: 700;
            color: var(--primary);
            text-shadow: 0 0 10px currentColor;
        }
        
        .data-grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 10px;
        }
        
        .data-item {
            background: rgba(0, 20, 40, 0.4);
            padding: 12px;
            border-radius: 10px;
            border: 1px solid rgba(0, 168, 255, 0.2);
        }
        
        .data-label {
            font-size: 0.65rem;
            color: var(--text-secondary);
            text-transform: uppercase;
            letter-spacing: 1px;
            margin-bottom: 4px;
        }
        
        .data-value {
            font-size: 1.1rem;
            font-weight: 600;
            color: var(--secondary);
            text-shadow: 0 0 8px var(--secondary);
        }
        
        .threat-level {
            padding: 15px;
            background: rgba(255, 42, 109, 0.1);
            border-radius: 12px;
            border: 1px solid rgba(255, 42, 109, 0.3);
        }
        
        .threat-label {
            font-size: 0.7rem;
            color: var(--text-secondary);
            text-transform: uppercase;
            letter-spacing: 1px;
            margin-bottom: 6px;
        }
        
        .threat-value {
            font-size: 1.1rem;
            font-weight: 600;
            color: #ff2a6d;
            text-shadow: 0 0 10px #ff2a6d;
        }
        
        .threat-bar {
            height: 6px;
            background: rgba(255, 42, 109, 0.2);
            border-radius: 3px;
            margin-top: 8px;
            overflow: hidden;
        }
        
        .threat-fill {
            height: 100%;
            background: linear-gradient(90deg, #ff2a6d, #ff6b9d);
            border-radius: 3px;
            width: 0%;
            transition: width 0.5s ease;
        }
        
        .performance {
            display: flex;
            justify-content: space-between;
            padding-top: 12px;
            border-top: 1px solid rgba(255, 255, 255, 0.1);
            font-size: 0.65rem;
            color: var(--text-secondary);
        }
        
        .scan-indicator {
            position: absolute;
            top: 15px;
            left: 0;
            right: 0;
            text-align: center;
            color: var(--primary);
            font-size: 1rem;
            opacity: 0.9;
            pointer-events: none;
            background: rgba(0, 0, 0, 0.5);
            padding: 8px 15px;
            border-radius: 20px;
            margin: 0 auto;
            width: fit-content;
            backdrop-filter: blur(10px);
            border: 1px solid rgba(0, 255, 136, 0.3);
        }
        
        .pulse {
            animation: pulse 2s infinite;
        }
        
        @keyframes pulse {
            0% { opacity: 1; }
            50% { opacity: 0.6; }
            100% { opacity: 1; }
        }
        
        .glow {
            text-shadow: 0 0 10px currentColor;
        }
        
        .fade-in {
            animation: fadeIn 0.8s ease-in;
        }
        
        @keyframes fadeIn {
            from { opacity: 0; transform: translateY(20px); }
            to { opacity: 1; transform: translateY(0); }
        }
        
        /* Responsividade */
        @media (max-width: 1024px) {
            .container {
                grid-template-columns: 1fr;
                grid-template-rows: auto 1fr auto;
            }
            
            .radar-container {
                min-height: 350px;
            }
            
            #radarCanvas {
                max-height: 400px;
            }
        }
        
        @media (max-width: 768px) {
            .container {
                padding: 10px;
                gap: 10px;
            }
            
            .header h1 {
                font-size: 2rem;
            }
            
            .radar-container {
                min-height: 300px;
            }
            
            #radarCanvas {
                max-height: 350px;
            }
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header fade-in">
            <h1>RADAR SYSTEM PRO</h1>
            <div class="subtitle">Active Surveillance Mode</div>
        </div>
        
        <div class="radar-section fade-in">
            <div class="radar-container">
                <canvas id="radarCanvas"></canvas>
                <div class="scan-indicator" id="scanIndicator">⬅️ ESQUERDA | 🎯 CENTRO | DIREITA ➡️</div>
            </div>
        </div>
        
        <div class="info-panel fade-in">
            <div class="status-grid">
                <div class="status-card">
                    <div class="status-label">Status do Sistema</div>
                    <div class="status-value pulse glow">ONLINE</div>
                </div>
                <div class="status-card">
                    <div class="status-label">Detecções Ativas</div>
                    <div class="status-value" id="activeDetections">0</div>
                </div>
            </div>
            
            <div class="data-grid">
                <div class="data-item">
                    <div class="data-label">Ângulo Atual</div>
                    <div class="data-value" id="angleValue">90°</div>
                </div>
                <div class="data-item">
                    <div class="data-label">Distância</div>
                    <div class="data-value" id="distanceValue">0.0 cm</div>
                </div>
                <div class="data-item">
                    <div class="data-label">Velocidade</div>
                    <div class="data-value" id="speedValue">0.0°/s</div>
                </div>
                <div class="data-item">
                    <div class="data-label">Atualização</div>
                    <div class="data-value" id="updateRate">0Hz</div>
                </div>
            </div>
            
            <div class="threat-level">
                <div class="threat-label">Nível de Ameaça</div>
                <div class="threat-value" id="threatLevel">BAIXO</div>
                <div class="threat-bar">
                    <div class="threat-fill" id="threatFill"></div>
                </div>
            </div>
            
            <div class="performance">
                <span>LATÊNCIA: <span id="latencyValue">0</span>ms</span>
                <span>FPS: <span id="fpsValue">0</span></span>
                <span>ATIVO: <span id="uptimeValue">0</span>s</span>
            </div>
        </div>
    </div>

    <script>
        // Configuração do radar AMPLIADO
        const canvas = document.getElementById('radarCanvas');
        const ctx = canvas.getContext('2d');
        
        // Inicializar dimensões
        function initCanvasSize() {
            const container = canvas.parentElement;
            canvas.width = container.clientWidth;
            canvas.height = container.clientHeight;
            
            // Para garantir que o canvas tenha uma altura mínima mesmo em telas pequenas
            const minHeight = 400;
            if (canvas.height < minHeight) {
                canvas.height = minHeight;
            }
        }
        
        let width, height, centerX, centerY, maxRadius;
        
        function updateCanvasMetrics() {
            width = canvas.width;
            height = canvas.height;
            centerX = width / 2;
            centerY = 0;
            // Aumentamos o raio máximo para usar mais espaço disponível
            maxRadius = Math.min(width, height) * 0.95;
        }
        
        // Estado do radar
        let currentAngle = 90;
        let scanDirection = 1;
        let distanceData = new Array(180).fill(0);
        let detectionHistory = new Array(180).fill(0);
        let sweepIntensity = new Array(180).fill(0);
        
        // Métricas de performance
        let lastUpdateTime = Date.now();
        let startTime = Date.now();
        let frameCount = 0;
        let lastFpsUpdate = Date.now();
        let currentFps = 0;
        let lastAngle = 90;
        
        // Converter ângulo físico para coordenadas visuais
        function physicalToVisual(physicalAngle) {
            return (180 - physicalAngle) % 360;
        }
        
        function getCoordinates(physicalAngle, distance) {
            const visualAngle = physicalToVisual(physicalAngle);
            const angleRad = (visualAngle * Math.PI) / 180;
            const normalizedDistance = Math.min(distance, 200);
            const radius = (normalizedDistance / 200) * maxRadius;
            
            return {
                x: centerX + radius * Math.cos(angleRad),
                y: centerY + radius * Math.sin(angleRad)
            };
        }
        
        // Redimensionamento responsivo
        window.addEventListener('resize', () => {
            initCanvasSize();
            updateCanvasMetrics();
        });
        
        // Inicialização
        function initRadar() {
            initCanvasSize();
            updateCanvasMetrics();
            requestAnimationFrame(drawRadar);
            setInterval(updateRadarData, 20);
            setInterval(updatePerformance, 1000);
        }
        
        // Atualizar dados do radar
        function updateRadarData() {
            const startTime = Date.now();
            
            fetch('/data')
                .then(response => response.json())
                .then(data => {
                    const latency = Date.now() - startTime;
                    
                    currentAngle = data.angle;
                    scanDirection = data.scanDirection;
                    
                    // Atualizar dados de distância
                    if (data.distance > 2 && data.distance < 400) {
                        distanceData[data.angle] = data.distance;
                        detectionHistory[data.angle] = Date.now();
                    }
                    
                    updateSweepIntensity(data.angle);
                    updateUI(data, latency);
                    updateThreatLevel(data.distance);
                    
                    lastUpdateTime = Date.now();
                })
                .catch(error => {
                    console.log('Sincronizando...');
                });
        }
        
        // Atualizar intensidade do sweep
        function updateSweepIntensity(angle) {
            for (let i = 0; i < 180; i++) {
                sweepIntensity[i] *= 0.8;
            }
            
            const sweepWidth = 8;
            for (let i = -sweepWidth; i <= sweepWidth; i++) {
                const idx = (angle + i + 180) % 180;
                const distance = Math.abs(i);
                const intensity = Math.max(0, 1 - (distance / sweepWidth));
                sweepIntensity[idx] = Math.max(sweepIntensity[idx], intensity);
            }
        }
        
        // Atualizar interface do usuário
        function updateUI(data, latency) {
            // Atualizar informações básicas
            document.getElementById('angleValue').textContent = data.angle + '°';
            document.getElementById('distanceValue').textContent = data.distance.toFixed(1) + ' cm';
            document.getElementById('latencyValue').textContent = latency;
            
            // Calcular velocidade angular
            const angleDiff = Math.abs(data.angle - lastAngle);
            const timeDiff = Date.now() - lastUpdateTime;
            const angularSpeed = timeDiff > 0 ? (angleDiff / (timeDiff / 1000)).toFixed(1) : '0.0';
            document.getElementById('speedValue').textContent = angularSpeed + '°/s';
            lastAngle = data.angle;
            
            // Atualizar indicador de posição
            const indicator = document.getElementById('scanIndicator');
            let position;
            if (data.angle < 60) position = "⬅️ ESQUERDA";
            else if (data.angle < 120) position = "🎯 CENTRO";
            else position = "DIREITA ➡️";
            indicator.textContent = `${position} | ${data.angle}°`;
            
            // Atualizar detecções ativas
            updateActiveDetections();
            
            // Atualizar taxa de atualização
            const updateRate = Math.round(1000 / Math.max(timeDiff, 1));
            document.getElementById('updateRate').textContent = updateRate + 'Hz';
        }
        
        // Atualizar detecções ativas
        function updateActiveDetections() {
            const now = Date.now();
            let activeCount = 0;
            
            for (let i = 0; i < 180; i++) {
                if (now - detectionHistory[i] < 3000 && distanceData[i] > 2) {
                    activeCount++;
                }
            }
            
            document.getElementById('activeDetections').textContent = activeCount;
        }
        
        // Atualizar nível de ameaça
        function updateThreatLevel(distance) {
            const threatFill = document.getElementById('threatFill');
            const threatLevel = document.getElementById('threatLevel');
            
            let threatPercent, levelText, levelColor;
            
            // distance <= 0 significa que nada foi detectado
            if (distance <= 0) {
                threatPercent = 10;
                levelText = 'BAIXO';
                levelColor = '#00ff88';
            } else if (distance < 30) {
                threatPercent = 100;
                levelText = 'CRÍTICO';
                levelColor = '#ff2a6d';
            } else if (distance < 60) {
                threatPercent = 70;
                levelText = 'ALTO';
                levelColor = '#ff6b9d';
            } else if (distance < 120) {
                threatPercent = 40;
                levelText = 'MÉDIO';
                levelColor = '#ffaa00';
            } else {
                threatPercent = 10;
                levelText = 'BAIXO';
                levelColor = '#00ff88';
            }
            
            threatFill.style.width = threatPercent + '%';
            threatFill.style.background = `linear-gradient(90deg, ${levelColor}, #ff6b9d)`;
            threatLevel.textContent = levelText;
            threatLevel.style.color = levelColor;
        }
        
        // Atualizar performance
        function updatePerformance() {
            const now = Date.now();
            frameCount++;
            
            // Calcular FPS
            if (now - lastFpsUpdate >= 1000) {
                currentFps = Math.round((frameCount * 1000) / (now - lastFpsUpdate));
                frameCount = 0;
                lastFpsUpdate = now;
                
                document.getElementById('fpsValue').textContent = currentFps;
            }
            
            // Atualizar tempo de atividade
            const uptime = Math.round((Date.now() - startTime) / 1000);
            document.getElementById('uptimeValue').textContent = uptime;
        }
        
        // Desenhar radar
        function drawRadar() {
            frameCount++;
            
            // Limpar canvas com fade suave
            ctx.fillStyle = 'rgba(5, 8, 17, 0.15)';
            ctx.fillRect(0, 0, width, height);
            
            drawRadarGrid();
            drawDetectionAreas();
            drawSweepArea();
            drawSweepLine();
            
            requestAnimationFrame(drawRadar);
        }
        
        // Desenhar grade do radar
        function drawRadarGrid() {
            ctx.strokeStyle = 'rgba(0, 255, 136, 0.15)';
            ctx.lineWidth = 1;
            ctx.fillStyle = 'rgba(0, 255, 136, 0.05)';
            
            // Semicírculo inferior
            ctx.beginPath();
            ctx.arc(centerX, centerY, maxRadius, 0, Math.PI, false);
            ctx.closePath();
            ctx.stroke();
            ctx.fill();
            
            // Anéis de distância
            for (let i = 1; i <= 4; i++) {
                const radius = (maxRadius * i) / 4;
                ctx.beginPath();
                ctx.arc(centerX, centerY, radius, 0, Math.PI, false);
                ctx.stroke();
            }
            
            // Linhas de ângulo principais
            drawAngleLine(0);
            drawAngleLine(90);
            drawAngleLine(180);
        }
        
        // Desenhar linha de ângulo
        function drawAngleLine(physicalAngle) {
            const coords = getCoordinates(physicalAngle, 200);
            
            ctx.strokeStyle = 'rgba(0, 255, 136, 0.25)';
            ctx.lineWidth = 1.5;
            
            ctx.beginPath();
            ctx.moveTo(centerX, centerY);
            ctx.lineTo(coords.x, coords.y);
            ctx.stroke();
        }
        
        // Desenhar áreas de detecção
        function drawDetectionAreas() {
            const now = Date.now();
            const fadeTime = 3000;
            
            for (let angle = 0; angle < 180; angle++) {
                const detectionAge = now - detectionHistory[angle];
                if (detectionAge < fadeTime && distanceData[angle] > 2) {
                    const opacity = 1 - (detectionAge / fadeTime);
                    const distance = distanceData[angle];
                    
                    const coords = getCoordinates(angle, distance);
                    
                    const sweepEffect = sweepIntensity[angle] * 0.6;
                    const totalOpacity = Math.min(1, opacity + sweepEffect);
                    
                    let color, size;
                    if (distance < 50) {
                        color = `rgba(255, 42, 109, ${totalOpacity * 0.6})`;
                        size = Math.max(10, 14 * (width / 800)); // Tamanho escalável
                    } else if (distance < 100) {
                        color = `rgba(255, 170, 0, ${totalOpacity * 0.5})`;
                        size = Math.max(7, 10 * (width / 800));
                    } else {
                        color = `rgba(0, 168, 255, ${totalOpacity * 0.4})`;
                        size = Math.max(5, 7 * (width / 800));
                    }
                    
                    ctx.fillStyle = color;
                    ctx.beginPath();
                    ctx.arc(coords.x, coords.y, size, 0, 2 * Math.PI);
                    ctx.fill();
                    
                    if (sweepEffect > 0.2) {
                        ctx.shadowBlur = 15;
                        ctx.shadowColor = color;
                        ctx.fill();
                        ctx.shadowBlur = 0;
                    }
                }
            }
        }
        
        // Desenhar área de varredura
        function drawSweepArea() {
            const sweepWidth = 20;
            const visualAngle = physicalToVisual(currentAngle);
            const currentAngleRad = (visualAngle * Math.PI) / 180;
            
            const gradient = ctx.createRadialGradient(
                centerX, centerY, maxRadius * 0.1,
                centerX, centerY, maxRadius
            );
            gradient.addColorStop(0, 'rgba(0, 255, 136, 0.25)');
            gradient.addColorStop(0.7, 'rgba(0, 255, 136, 0.08)');
            gradient.addColorStop(1, 'transparent');
            
            ctx.fillStyle = gradient;
            ctx.beginPath();
            ctx.moveTo(centerX, centerY);
            ctx.arc(
                centerX, centerY, maxRadius,
                currentAngleRad - (sweepWidth * Math.PI / 360),
                currentAngleRad + (sweepWidth * Math.PI / 360)
            );
            ctx.closePath();
            ctx.fill();
        }
        
        // Desenhar linha de varredura
        function drawSweepLine() {
            const coords = getCoordinates(currentAngle, 200);
            
            const gradient = ctx.createLinearGradient(
                centerX, centerY,
                coords.x, coords.y
            );
            gradient.addColorStop(0, 'rgba(0, 255, 136, 0.9)');
            gradient.addColorStop(0.7, 'rgba(0, 255, 136, 0.5)');
            gradient.addColorStop(1, 'rgba(0, 255, 136, 0.2)');
            
            ctx.strokeStyle = gradient;
            ctx.lineWidth = 3;
            ctx.shadowBlur = 20;
            ctx.shadowColor = '#00ff88';
            
            ctx.beginPath();
            ctx.moveTo(centerX, centerY);
            ctx.lineTo(coords.x, coords.y);
            ctx.stroke();
            
            ctx.shadowBlur = 0;
            ctx.fillStyle = '#00ff88';
            ctx.beginPath();
            ctx.arc(coords.x, coords.y, 5, 0, 2 * Math.PI);
            ctx.fill();
            ctx.shadowBlur = 15;
            ctx.fill();
            ctx.shadowBlur = 0;
        }
        
        window.addEventListener('load', initRadar);
    </script>
</body>
</html>
)rawliteral";

// ... O resto do código Arduino permanece EXATAMENTE IGUAL ...

// Função de medição de distância
float calculateDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH, 30000);
  
  if (duration == 0) {
    return 0.0;
  }
  
  float distance = duration * 0.0343 / 2;
  
  if (distance > 400 || distance < 2) {
    return 0.0;
  }
  
  return distance;
}

// Atualizar intensidade do sweep
void updateSweepIntensity() {
  for (int i = 0; i < HISTORY_SIZE; i++) {
    sweepIntensity[i] *= 0.7;
  }
  
  sweepIntensity[currentAngle] = 1.0;
  
  for (int i = 1; i <= 3; i++) {
    int prevAngle = currentAngle - i;
    int nextAngle = currentAngle + i;
    
    float neighborIntensity = 1.0 - (i * 0.2);
    
    if (prevAngle >= 0) {
      sweepIntensity[prevAngle] = maxFloat(sweepIntensity[prevAngle], neighborIntensity);
    }
    if (nextAngle < 180) {
      sweepIntensity[nextAngle] = maxFloat(sweepIntensity[nextAngle], neighborIntensity);
    }
  }
}

// Sistema de varredura
void updateRadarScan() {
  unsigned long currentTime = millis();
  
  if (currentTime - lastServoMove >= SERVO_MOVE_DELAY) {
    lastServoMove = currentTime;
    
    currentAngle += scanDirection;
    
    if (currentAngle >= 180) {
      scanDirection = -1;
      currentAngle = 179;
    } else if (currentAngle <= 0) {
      scanDirection = 1;
      currentAngle = 1;
    }
    
    radarServo.write(currentAngle);
    updateSweepIntensity();
  }
  
  if (currentTime - lastSensorRead >= SENSOR_READ_DELAY) {
    lastSensorRead = currentTime;
    
    float newDistance = calculateDistance();
    
    if (newDistance != currentDistance) {
      currentDistance = newDistance;
      
      if (currentDistance > 0) {
        distanceHistory[currentAngle] = currentDistance;
        detectionTime[currentAngle] = currentTime;
      }
    }
  }
}

void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void handleData() {
  String json = "{";
  json += "\"angle\":" + String(currentAngle) + ",";
  json += "\"distance\":" + String(currentDistance) + ",";
  json += "\"scanDirection\":" + String(scanDirection);
  json += "}";
  
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-cache");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  digitalWrite(trigPin, LOW);
  
  radarServo.attach(radarServoPin);
  radarServo.write(90);
  delay(500);
  
  for (int i = 0; i < HISTORY_SIZE; i++) {
    distanceHistory[i] = 0.0;
    detectionTime[i] = 0;
    sweepIntensity[i] = 0.0;
  }
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Conectado! IP: " + WiFi.localIP().toString());
  } else {
    WiFi.softAP("Radar_Pro", "12345678");
    Serial.println("📶 Modo AP: " + WiFi.softAPIP().toString());
  }
  
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
  
  Serial.println("🎯 Radar System Pro - Gráfico Ampliado Ativado");
}

void loop() {
  server.handleClient();
  updateRadarScan();
}
