function normalizar_senales()
% NORMALIZAR_SENALES - Importa señales de TXT, normaliza a media cero y guarda

    %% Cargar múltiples archivos TXT
    [filenames, pathname] = uigetfile('*.txt', 'Seleccione los archivos de señal', 'MultiSelect', 'on');
    
    if isequal(filenames, 0)
        return;
    end
    
    % Convertir a cell array si solo se selecciona un archivo
    if ischar(filenames)
        filenames = {filenames};
    end
    
    %% Procesar cada señal
    for i = 1:length(filenames)
        % Cargar señal
        filepath = fullfile(pathname, filenames{i});
        data = load(filepath);
        
        if size(data, 2) > 1
            senal_original = data(:, 1);
        else
            senal_original = data;
        end
        
        senal_original = senal_original(:);
        
        %% Normalizar a media cero
        media_original = mean(senal_original);
        senal_normalizada = senal_original - media_original;
        
        % Verificar que la media sea cero (aproximadamente)
        media_normalizada = mean(senal_normalizada);
        
        %% Crear vector de tiempo (asumiendo 200 Hz)
        Fs = 200;
        N = length(senal_original);
        t = (0:N-1)/Fs;
        
        %% Guardar señal normalizada con nombres result1, result2, etc.
        archivo_normalizado = fullfile(pathname, sprintf('result%d.txt', i));
        
        % Guardar como columna simple
        dlmwrite(archivo_normalizado, senal_normalizada, 'precision', '%.6f');
        
        %% Graficar señal original vs normalizada
        fig = figure('Position', [100, 100, 1000, 600], 'Visible', 'off');
        
        % Señal original
        subplot(2,1,1);
        plot(t, senal_original, 'b', 'LineWidth', 1.5);
        title(['Señal Original - ' filenames{i}], 'Interpreter', 'none');
        xlabel('Tiempo (s)');
        ylabel('Amplitud');
        grid on;
        legend(sprintf('Media: %.4f', media_original), 'Location', 'best');
        
        % Señal normalizada
        subplot(2,1,2);
        plot(t, senal_normalizada, 'r', 'LineWidth', 1.5);
        title(sprintf('Señal Normalizada - result%d.txt', i));
        xlabel('Tiempo (s)');
        ylabel('Amplitud');
        grid on;
        legend(sprintf('Media: %.6f', media_normalizada), 'Location', 'best');
        
        %% Guardar gráfico
        archivo_grafico = fullfile(pathname, sprintf('result%d_comparacion.png', i));
        saveas(fig, archivo_grafico);
        close(fig);
        
        %% Mostrar información breve por consola
        fprintf('Procesada: %s\n', filenames{i});
        fprintf('  Media original: %.6f\n', media_original);
        fprintf('  Media normalizada: %.6f\n', media_normalizada);
        fprintf('  Archivo guardado: %s\n', archivo_normalizado);
        fprintf('  Gráfico guardado: %s\n\n', archivo_grafico);
    end
    
    fprintf('=== NORMALIZACIÓN COMPLETADA ===\n');
    fprintf('Total de señales procesadas: %d\n', length(filenames));
    fprintf('Archivos generados:\n');
    for i = 1:length(filenames)
        fprintf('  result%d.txt\n', i);
        fprintf('  result%d_comparacion.png\n', i);
    end
end