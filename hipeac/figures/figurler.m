% HiPEAC raporu figurleri. Veri: olcum-3mimari-20261119/olcum/ozet_*.csv (19 Kasim 2026 olcumu)
% Calistirma: matlab -batch "run('~/Downloads/HiPEAC_figurler/figurler.m')"
% Cikti: ayni klasore fig*.pdf (vektor, LaTeX icin) ve fig*.png (300 dpi, onizleme)

D   = fullfile(getenv('HOME'), 'PIMeval-HIPEAC-deney5/hipeac/deney5/olcum-3mimari-20261119/olcum');
OUT = fileparts(mfilename('fullpath'));
if isempty(OUT), OUT = fullfile(getenv('HOME'), 'Downloads/HiPEAC_figurler'); end

% Surum renkleri: her figurde ayni (U mavi, H turuncu, N yesil-mavi)
C.U = hex('#2a78d6'); C.H = hex('#eb6834'); C.N = hex('#1baf7a');
INK = hex('#0b0b0b'); INK2 = hex('#52514e'); GRID = hex('#d9d8d4');
FONT = 'Times'; FS = 8;

M = readtable(fullfile(D, 'ozet_medyan.csv'), 'TextType', 'string');
G = readtable(fullfile(D, 'ozet_geomean.csv'), 'TextType', 'string');
R = readtable(fullfile(D, 'ozet_tarama_grain.csv'), 'TextType', 'string');

ARCH  = ["BANK_LEVEL", "FULCRUM", "BITSIMD_V_AP"];
ANAME = ["Bank-level", "Fulcrum", "Bit-serial (BitSIMD-V-AP)"];
ASHORT = ["Bank-level", "Fulcrum", "Bit-serial"];

% Benchmark sirasi: bank-level 12T'de N hizlanmasina gore azalan; butun panellerde ayni
sel = M.arch == "BANK_LEVEL" & M.threads == 12 & M.version == "N" & M.bench ~= "brightness";
[~, o] = sort(M.speedup_vs_U(sel), 'descend');
B = M.bench(sel); B = B(o);
BL = B; BL(BL == "linear-regression") = "lin-reg"; BL(BL == "triangle-count") = "tri-count";

%% Sekil 1: benchmark basina hizlanma (U'ya gore), 3 mimari, 12 thread
f = newfig(7.16, 4.1);
t = tiledlayout(f, 3, 1, 'TileSpacing', 'compact', 'Padding', 'compact');
for i = 1:3
    ax = nexttile(t); hold(ax, 'on');
    Y = zeros(numel(B) + 1, 2);
    for j = 1:numel(B)
        Y(j, 1) = pick(M, ARCH(i), 12, B(j), "H");
        Y(j, 2) = pick(M, ARCH(i), 12, B(j), "N");
    end
    Y(end, 1) = gm(G, ARCH(i), 12, "U/H");
    Y(end, 2) = gm(G, ARCH(i), 12, "U/N");
    X = [1:numel(B), numel(B) + 1.6];
    b = bar(ax, X, Y, 0.82, 'grouped', 'BaseValue', 1, 'EdgeColor', 'w', 'LineWidth', 0.6);
    b(1).FaceColor = C.H; b(2).FaceColor = C.N;
    set(ax, 'YScale', 'log', 'YLim', [0.8 120], 'YTick', [1 2 5 10 20 50 100], ...
        'XLim', [0.4, X(end) + 0.6], 'XTick', X);
    yline(ax, 1, 'Color', INK2, 'LineWidth', 0.6);
    xline(ax, numel(B) + 0.8, ':', 'Color', INK2, 'LineWidth', 0.6);
    % yalniz geometrik ortalama cubuklari etiketli
    for s = 1:2
        text(ax, b(s).XEndPoints(end), Y(end, s) * 1.12, sprintf('%.1f\\times', Y(end, s)), ...
            'HorizontalAlignment', 'center', 'VerticalAlignment', 'bottom', 'FontName', FONT, 'FontSize', FS - 1, 'Color', INK);
    end
    if i == 3, set(ax, 'XTickLabel', [BL; "geomean"]); else, set(ax, 'XTickLabel', []); end
    title(ax, ANAME(i), 'FontWeight', 'normal', 'FontSize', FS, 'Color', INK);
    style(ax, FONT, FS, INK2, GRID);
    if i == 1
        legend(ax, b, ["Fast paths, original pool (H)", "Fast paths + new pool (N)"], ...
            'Location', 'northeast', 'Orientation', 'horizontal', 'Box', 'off', 'FontSize', FS);
    end
end
ylabel(t, 'Speedup over original PIMeval (log)', 'FontName', FONT, 'FontSize', FS, 'Color', INK);
save2(f, OUT, 'fig1_speedup_per_benchmark');

%% Sekil 2: mimari basina geometrik ortalama, 12T ve 1T
f = newfig(3.5, 2.2);
t = tiledlayout(f, 1, 2, 'TileSpacing', 'compact', 'Padding', 'compact');
TH = [12 1]; TN = ["12 threads", "1 thread"];
for k = 1:2
    ax = nexttile(t); hold(ax, 'on');
    Y = zeros(3, 2);
    for i = 1:3
        Y(i, 1) = gm(G, ARCH(i), TH(k), "U/H");
        Y(i, 2) = gm(G, ARCH(i), TH(k), "U/N");
    end
    b = bar(ax, 1:3, Y, 0.92, 'grouped', 'EdgeColor', 'w', 'LineWidth', 0.6);
    b(1).FaceColor = C.H; b(2).FaceColor = C.N;
    for s = 1:2
        for i = 1:3
            text(ax, b(s).XEndPoints(i), Y(i, s) + 0.15, sprintf('%.1f', Y(i, s)), 'HorizontalAlignment', 'center', ...
                'VerticalAlignment', 'bottom', 'FontName', FONT, 'FontSize', FS - 2.5, 'Color', INK);
        end
    end
    set(ax, 'XTick', 1:3, 'XTickLabel', ASHORT, 'YLim', [0 10], 'XLim', [0.4 3.6]);
    title(ax, TN(k), 'FontWeight', 'normal', 'FontSize', FS, 'Color', INK);
    style(ax, FONT, FS, INK2, GRID);
    if k == 1
        ylabel(ax, 'Geomean speedup over original', 'FontSize', FS, 'Color', INK);
        lg = legend(ax, b, ["Fast paths, original pool (H)", "Fast paths + new pool (N)"], 'Orientation', 'horizontal', 'Box', 'off', 'FontSize', FS - 1);
        lg.Layout.Tile = 'north';
    end
end
save2(f, OUT, 'fig2_geomean_per_architecture');

%% Sekil 3: thread olceklenmesi (1T suresi / 12T suresi), bank-level, surum basina
f = newfig(7.16, 2.0);
ax = axes(f); hold(ax, 'on');
B3 = B; BL3 = BL;   % relu 1T 20 Kasim ek olcumuyle eklendi
V = ["U", "H", "N"]; Y = zeros(numel(B3), 3);
for j = 1:numel(B3)
    for v = 1:3
        Y(j, v) = wall(M, "BANK_LEVEL", 1, B3(j), V(v)) / wall(M, "BANK_LEVEL", 12, B3(j), V(v));
    end
end
b = bar(ax, 1:numel(B3), Y, 0.85, 'grouped', 'BaseValue', 1, 'EdgeColor', 'w', 'LineWidth', 0.6);
b(1).FaceColor = C.U; b(2).FaceColor = C.H; b(3).FaceColor = C.N;
yline(ax, 1, 'Color', INK, 'LineWidth', 0.7);
set(ax, 'YScale', 'log', 'YLim', [0.015 12], 'YTick', [0.02 0.05 0.1 0.2 0.5 1 2 5 10], ...
    'YTickLabel', ["0.02" "0.05" "0.1" "0.2" "0.5" "1" "2" "5" "10"], 'XTick', 1:numel(B3), 'XTickLabel', BL3, 'XLim', [0.4 numel(B3) + 0.6]);
ylabel(ax, {'T_{1 thread} / T_{12 threads}', '(>1: threads help)'}, 'FontSize', FS, 'Color', INK);
style(ax, FONT, FS, INK2, GRID);
legend(ax, b, ["Original (U)", "Fast paths, original pool (H)", "Fast paths + new pool (N)"], ...
    'Location', 'northoutside', 'Orientation', 'horizontal', 'Box', 'off', 'FontSize', FS);
save2(f, OUT, 'fig3_thread_scaling_bank_level');

%% Sekil 4: grain taramasi, mimari basina geometrik ortalama (20 us'ye gore)
f = newfig(3.5, 1.55);
ax = axes(f); hold(ax, 'on');
GR = [5 10 20 40 80]; AC = {C.U, C.H, C.N}; MK = {'o', 's', '^'};
h = gobjects(3, 1);
for i = 1:3
    y = zeros(size(GR));
    for g = 1:numel(GR)
        s = R.arch == ARCH(i) & R.grain_us == GR(g) & R.bench ~= "brightness";
        y(g) = exp(mean(log(R.relative_to_grain20(s))));
    end
    h(i) = plot(ax, GR, y, ['-' MK{i}], 'Color', AC{i}, 'MarkerFaceColor', AC{i}, 'MarkerEdgeColor', 'w', 'LineWidth', 1.4, 'MarkerSize', 5);
end
yline(ax, 1, 'Color', INK2, 'LineWidth', 0.6);
set(ax, 'XScale', 'log', 'XTick', GR, 'XLim', [4 100], 'YLim', [0.95 1.05], 'YTick', 0.95:0.025:1.05);
xlabel(ax, 'PIMEVAL\_PAR\_GRAIN\_US (\mus)', 'FontSize', FS, 'Color', INK);
ylabel(ax, 'Run time vs. 20 \mus (geomean)', 'FontSize', FS, 'Color', INK);
style(ax, FONT, FS, INK2, GRID);
legend(ax, h, ASHORT, 'Location', 'north', 'Orientation', 'horizontal', 'Box', 'off', 'FontSize', FS);
save2(f, OUT, 'fig4_grain_sweep');

%% Sekil 5: dagitim karari, zamanlama probu vs gshare vs hibrit (13 Kasim, tahminci-hibrit-20261113)
P = readtable(fullfile(OUT, 'ozet_tahminci.csv'), 'TextType', 'string');
PN = ["Timing probe", "gshare", "Hybrid"];
f = newfig(3.5, 1.5);
t = tiledlayout(f, 1, 2, 'TileSpacing', 'compact', 'Padding', 'compact');
VAL = {P.wrong_decisions, P.time_vs_probe_geomean};
YL = {'Wrong decisions', 'Relative run time'};
LIM = {[0 300], [0 1.4]}; FMT = {'%d', '%.2f'};
for k = 1:2
    ax = nexttile(t); hold(ax, 'on');
    y = VAL{k};
    b = bar(ax, 1:3, y, 0.6, 'FaceColor', C.N, 'EdgeColor', 'w');
    for i = 1:3
        text(ax, i, y(i) + LIM{k}(2) * 0.02, sprintf(FMT{k}, y(i)), 'HorizontalAlignment', 'center', ...
            'VerticalAlignment', 'bottom', 'FontName', FONT, 'FontSize', FS - 1, 'Color', INK);
    end
    if k == 2, yline(ax, 1, 'Color', INK2, 'LineWidth', 0.6); end
    set(ax, 'XTick', 1:3, 'XTickLabel', PN, 'XLim', [0.4 3.6], 'YLim', LIM{k});
    ylabel(ax, YL{k}, 'FontSize', FS, 'Color', INK);
    style(ax, FONT, FS, INK2, GRID);
end
save2(f, OUT, 'fig5_dispatch_predictors');
disp('figurler yazildi');

%% yardimcilar
function c = hex(s), c = sscanf(s(2:end), '%2x%2x%2x', [1 3]) / 255; end
function f = newfig(w, h)
    f = figure('Visible', 'off', 'Units', 'inches', 'Position', [0 0 w h], 'Color', 'w');
end
function v = pick(M, a, t, b, ver)
    v = M.speedup_vs_U(M.arch == a & M.threads == t & M.bench == b & M.version == ver);
end
function v = wall(M, a, t, b, ver)
    v = M.wall_median_s(M.arch == a & M.threads == t & M.bench == b & M.version == ver);
end
function v = gm(G, a, t, c)
    v = G.geomean(G.arch == a & G.threads == t & G.comparison == c);
end
function style(ax, font, fs, ink2, grid)
    set(ax, 'FontName', font, 'FontSize', fs, 'XColor', ink2, 'YColor', ink2, 'TickDir', 'out', ...
        'Box', 'off', 'YGrid', 'on', 'XGrid', 'off', 'GridColor', grid, 'GridAlpha', 1, 'LineWidth', 0.5, ...
        'TickLength', [0.005 0.005], 'Layer', 'bottom');
    ax.YMinorGrid = 'off'; ax.YMinorTick = 'off';
end
function save2(f, out, name)
    exportgraphics(f, fullfile(out, [name '.pdf']), 'ContentType', 'vector', 'BackgroundColor', 'w');
    exportgraphics(f, fullfile(out, [name '.png']), 'Resolution', 300, 'BackgroundColor', 'w');
end
