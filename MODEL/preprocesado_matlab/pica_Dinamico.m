% Obtener lista de todos los archivos resultX.txt en el directorio
archivos = dir('presion_10_valores.txt');
if isempty(archivos)
    error('No se encontraron archivos result*.txt en el directorio actual');
end

% Solicitar intervalo al usuario para todas las señales
inicio_intervalo = input('Inicio del intervalo (segundos, ej. 3): ');
fin_intervalo = input('Fin del intervalo (segundos, ej. 5): ');

fs = 200; % Frecuencia de muestreo (400 Hz)

% Procesar cada archivo encontrado
for i = 1:length(archivos)
    nombre_archivo = archivos(i).name;
    fprintf('\nProcesando archivo: %s\n', nombre_archivo);
    
    try
        % Cargar la señal
        datos = load(nombre_archivo);
        
        % Extraer número de señal del nombre del archivo
        num_senal = sscanf(nombre_archivo, 'result%d.txt');
        
        % Convertir a muestras y validar
        inicio_muestra = round(inicio_intervalo * fs) + 1;
        fin_muestra = round(fin_intervalo * fs);

        if fin_muestra > length(datos) || inicio_muestra > fin_muestra || inicio_muestra < 1
            warning('Intervalo inválido para %s. Saltando este archivo.', nombre_archivo);
            continue;
        end

        % Extraer el intervalo
        intervalo = datos(inicio_muestra:fin_muestra);
        tiempo_intervalo = (inicio_muestra-1:fin_muestra-1)/fs;

        % Crear carpeta para esta señal
        carpeta_salida = sprintf('Intervalos_Senal_%d', num_senal);
        if ~exist(carpeta_salida, 'dir')
            mkdir(carpeta_salida);
        end

        % Guardar el intervalo
        nombre_archivo_intervalo = fullfile(carpeta_salida, ...
            sprintf('intervalo_%.1f_a_%.1fs.txt', inicio_intervalo, fin_intervalo));
        dlmwrite(nombre_archivo_intervalo, intervalo, 'precision', '%.6f');
        
        % Graficar (opcional, comentar si no se necesitan gráficos)
        figure('Position', [100, 100, 1000, 500]);
        
        % Señal completa con intervalo resaltado
        subplot(2,1,1);
        plot((0:length(datos)-1)/fs, datos, 'Color', [0.7, 0.7, 0.7], 'LineWidth', 1);
        hold on;
        plot(tiempo_intervalo, intervalo, 'Color', [0, 0.4470, 0.7410], 'LineWidth', 1.5);
        title(sprintf('%s (Intervalo %.1f-%.1f s)', nombre_archivo, inicio_intervalo, fin_intervalo), ...
            'FontSize', 14, 'FontWeight', 'bold');
        xlabel('Tiempo (s)', 'FontSize', 12);
        ylabel('Amplitud', 'FontSize', 12);
        grid on;
        legend('Señal completa', 'Intervalo seleccionado', 'Location', 'northwest');
        xlim([0, length(datos)/fs]);
        
        % Detalle del intervalo
        subplot(2,1,2);
        plot(tiempo_intervalo, intervalo, 'Color', [0, 0.4470, 0.7410], 'LineWidth', 1.5);
        title(sprintf('Detalle del Intervalo (%.1f-%.1f s)', inicio_intervalo, fin_intervalo), ...
            'FontSize', 14, 'FontWeight', 'bold');
        xlabel('Tiempo (s)', 'FontSize', 12);
        ylabel('Amplitud', 'FontSize', 12);
        grid on;
        xlim([tiempo_intervalo(1), tiempo_intervalo(end)]);
        
        fprintf('Intervalo guardado en: %s\n', nombre_archivo_intervalo);
        
    catch ME
        warning('Error procesando %s: %s', nombre_archivo, ME.message);
    end
end

fprintf('\nProcesamiento completado para %d archivos.\n', length(archivos));