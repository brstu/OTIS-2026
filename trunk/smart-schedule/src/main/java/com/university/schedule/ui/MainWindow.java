package com.university.schedule.ui;

import com.formdev.flatlaf.FlatDarkLaf;
import com.formdev.flatlaf.FlatLightLaf;
import com.university.schedule.export.ExcelExporter;
import com.university.schedule.export.PdfExporter;
import com.university.schedule.logic.ScheduleGenerator;
import com.university.schedule.logic.ScheduleValidator;
import com.university.schedule.model.*;
import com.university.schedule.storage.JsonStorageService;

import javax.swing.*;
import javax.swing.border.EmptyBorder;
import javax.swing.table.DefaultTableModel;
import java.awt.*;
import java.awt.event.*;
import java.awt.font.TextAttribute;
import java.io.File;
import java.util.*;
import java.util.List;

public class MainWindow extends JFrame {

    private final GlobalSettings settings;
    private final ScheduleContext context;
    private final JsonStorageService storage;
    private final ScheduleValidator validator = new ScheduleValidator();
    private final ScheduleGenerator generator = new ScheduleGenerator();

    // Навигация веб-портала: Факультет -> Курс -> Специальность -> Сетка
    private CardLayout navLayout;
    private JPanel navCards;
    private JPanel facultiesPanel;
    private JPanel coursesPanel;
    private JPanel specialtiesPanel;

    private String selectedFaculty = null;
    private Integer selectedCourse = null;
    private String selectedSpecialty = null;

    private JPanel breadcrumbPanel;
    private JLabel sheetHeaderLabel;
    private JPanel gridContainer;
    private JScrollPane gridScrollPane;

    // Фильтры сетки
    private JComboBox<String> groupFilterBox;
    private JComboBox<String> teacherFilterBox;
    private JComboBox<String> typeFilterBox;

    // Статусная строка и масштабирование
    private JLabel statusLabel;
    private JLabel zoomLabel;
    private JSlider zoomSlider;
    private JLabel universityBanner;
    private JButton autoBtn;
    private JButton themeToggleBtn;

    // Обновление таблиц справочников и логов
    private Runnable refreshLogsAction;
    private Runnable refreshSubjectsAction;

    private double zoomFactor = 1.0;
    private int currentFontSize = 12;
    private int gridGap = 4;
    private String universityTitle = "БрГТУ — Брестский государственный технический университет";

    private Color accentColor = new Color(124, 58, 237);
    private Color headerBg = new Color(243, 232, 255);
    private Color headerFg = new Color(76, 29, 149);
    private Color cardBg = Color.WHITE;
    private boolean isDarkTheme = false;

    private static final List<String> BRGTU_FACULTIES = List.of(
            "Факультет электронно-информационных систем (ФЭИС)",
            "Экономический факультет (ЭФ)",
            "Машиностроительный факультет (МСФ)",
            "Архитектурно-строительный факультет (АСФ)",
            "Факультет инженерных систем и экологии (ФИСЭ)"
    );

    public MainWindow(GlobalSettings settings, ScheduleContext context, JsonStorageService storage) {
        this.settings = settings;
        this.context = context;
        this.storage = storage;

        ToolTipManager.sharedInstance().setInitialDelay(120);
        ToolTipManager.sharedInstance().setDismissDelay(15000);

        setTitle("SmartSchedule БрГТУ — Расписание учебных занятий");
        setSize(1360, 860);
        setLocationRelativeTo(null);
        setDefaultCloseOperation(JFrame.DO_NOTHING_ON_CLOSE);
        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                try {
                    context.addLog("Система", "Сохранение данных и закрытие программы");
                    storage.saveGlobalSettings(settings, new File("data/global_settings.json"));
                    storage.saveScheduleContext(context, new File("data/schedule_demo.json"));
                } catch (Exception ex) {
                    ex.printStackTrace();
                }
                System.exit(0);
            }
        });

        setLayout(new BorderLayout());

        // Верхняя шапка
        JPanel bannerPanel = new JPanel(new BorderLayout());
        bannerPanel.setBorder(new EmptyBorder(8, 16, 4, 16));
        universityBanner = new JLabel(universityTitle);
        universityBanner.setFont(new Font("Segoe UI", Font.BOLD, 16));
        universityBanner.setForeground(accentColor);
        bannerPanel.add(universityBanner, BorderLayout.WEST);

        themeToggleBtn = new JButton("Тёмная тема");
        themeToggleBtn.setFont(new Font("Segoe UI", Font.BOLD, 12));
        themeToggleBtn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        themeToggleBtn.addActionListener(e -> toggleTheme());
        bannerPanel.add(themeToggleBtn, BorderLayout.EAST);
        add(bannerPanel, BorderLayout.NORTH);

        // Главные вкладки (Экспорт вынесен в отдельную вкладку по п. 4)
        JTabbedPane tabs = new JTabbedPane();
        tabs.setFont(new Font("Segoe UI", Font.BOLD, 13));
        tabs.addTab("Расписание БрГТУ", createNavigationPortal());
        tabs.addTab("Справочники", createDictionariesTab());
        tabs.addTab("Экспорт и отчёты", createExportTab());
        tabs.addTab("Журнал действий", createLogsTab());
        tabs.addTab("Настройки", createSettingsTab());

        tabs.addChangeListener(e -> {
            if (tabs.getSelectedIndex() == 3 && refreshLogsAction != null) {
                refreshLogsAction.run();
            }
        });

        add(tabs, BorderLayout.CENTER);
        add(createStatusBar(), BorderLayout.SOUTH);

        context.addLog("Система", "Запуск приложения SmartSchedule БрГТУ");
        rebuildFacultiesScreen();
    }

    private void toggleTheme() {
        isDarkTheme = !isDarkTheme;
        try {
            if (isDarkTheme) {
                UIManager.setLookAndFeel(new FlatDarkLaf());
                accentColor = new Color(139, 92, 246);
                headerBg = new Color(45, 48, 62);
                headerFg = new Color(225, 230, 245);
                cardBg = new Color(36, 39, 48);
                themeToggleBtn.setText("Светлая тема");
            } else {
                UIManager.setLookAndFeel(new FlatLightLaf());
                accentColor = new Color(124, 58, 237);
                headerBg = new Color(243, 232, 255);
                headerFg = new Color(76, 29, 149);
                cardBg = Color.WHITE;
                themeToggleBtn.setText("Тёмная тема");
            }
            universityBanner.setForeground(accentColor);
            if (autoBtn != null) {
                autoBtn.setBackground(accentColor);
                autoBtn.setForeground(Color.WHITE);
            }
            SwingUtilities.updateComponentTreeUI(this);
            rebuildFacultiesScreen();
            refreshGrid();
        } catch (Exception ex) {
            ex.printStackTrace();
        }
    }

    // ==================== НИЖНЯЯ ПАНЕЛЬ + МАСШТАБИРОВАНИЕ (п. 5) ====================
    private JPanel createStatusBar() {
        JPanel bar = new JPanel(new BorderLayout(12, 0));
        bar.setBorder(new EmptyBorder(6, 14, 6, 14));

        statusLabel = new JLabel("Готово к работе");
        statusLabel.setFont(new Font("Segoe UI", Font.BOLD, currentFontSize));
        bar.add(statusLabel, BorderLayout.WEST);

        // Блок масштабирования перенесён в правую часть нижней панели
        JPanel zoomPanel = new JPanel(new FlowLayout(FlowLayout.RIGHT, 6, 0));
        JLabel zTitle = new JLabel("Масштаб сетки:");
        zTitle.setFont(new Font("Segoe UI", Font.PLAIN, 11));

        JButton zoomOutBtn = new JButton("−");
        zoomOutBtn.setMargin(new Insets(1, 7, 1, 7));
        zoomOutBtn.setToolTipText("Уменьшить масштаб");
        zoomOutBtn.addActionListener(e -> setZoomPercent((int) Math.round(zoomFactor * 100) - 10));

        zoomSlider = new JSlider(60, 160, 100);
        zoomSlider.setPreferredSize(new Dimension(120, 20));
        zoomSlider.setToolTipText("Масштаб сетки (или Ctrl + колесо мыши)");
        zoomSlider.addChangeListener(e -> {
            int val = zoomSlider.getValue();
            zoomFactor = val / 100.0;
            if (zoomLabel != null) zoomLabel.setText(val + "%");
            refreshGrid();
        });

        zoomLabel = new JLabel("100%");
        zoomLabel.setFont(new Font("Segoe UI", Font.BOLD, 11));
        zoomLabel.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        zoomLabel.setToolTipText("Нажмите, чтобы сбросить масштаб на 100%");
        zoomLabel.addMouseListener(new MouseAdapter() {
            @Override
            public void mouseClicked(MouseEvent e) {
                setZoomPercent(100);
            }
        });

        JButton zoomInBtn = new JButton("+");
        zoomInBtn.setMargin(new Insets(1, 7, 1, 7));
        zoomInBtn.setToolTipText("Увеличить масштаб");
        zoomInBtn.addActionListener(e -> setZoomPercent((int) Math.round(zoomFactor * 100) + 10));

        zoomPanel.add(zTitle);
        zoomPanel.add(zoomOutBtn);
        zoomPanel.add(zoomSlider);
        zoomPanel.add(zoomLabel);
        zoomPanel.add(zoomInBtn);

        bar.add(zoomPanel, BorderLayout.EAST);
        return bar;
    }

    private void setZoomPercent(int percent) {
        int clamped = Math.max(60, Math.min(160, percent));
        if (zoomSlider != null && zoomSlider.getValue() != clamped) {
            zoomSlider.setValue(clamped);
        } else {
            zoomFactor = clamped / 100.0;
            if (zoomLabel != null) zoomLabel.setText(clamped + "%");
            refreshGrid();
        }
    }

    // ==================== ВЕБ-ПОРТАЛ: БрГТУ -> ФАКУЛЬТЕТ -> КУРС -> СПЕЦИАЛЬНОСТЬ -> СЕТКА (п. 3) ====================
    private JPanel createNavigationPortal() {
        navLayout = new CardLayout();
        navCards = new JPanel(navLayout);

        facultiesPanel = new JPanel(new BorderLayout(12, 12));
        facultiesPanel.setBorder(new EmptyBorder(20, 24, 20, 24));

        coursesPanel = new JPanel(new BorderLayout(12, 12));
        coursesPanel.setBorder(new EmptyBorder(20, 24, 20, 24));

        specialtiesPanel = new JPanel(new BorderLayout(12, 12));
        specialtiesPanel.setBorder(new EmptyBorder(20, 24, 20, 24));

        JPanel scheduleScreen = createScheduleTab();
        navCards.add(facultiesPanel, "FACULTIES");
        navCards.add(coursesPanel, "COURSES");
        navCards.add(specialtiesPanel, "SPECIALTIES");
        navCards.add(scheduleScreen, "GRID");
        navLayout.show(navCards, "FACULTIES");
        return navCards;
    }

    private JLabel createWebLink(String text, boolean isCurrent, Runnable onClick) {
        JLabel link = new JLabel(text);
        Font base = new Font("Segoe UI", isCurrent ? Font.BOLD : Font.PLAIN, currentFontSize + 1);
        if (!isCurrent && onClick != null) {
            Map<TextAttribute, Object> attrs = new HashMap<>(base.getAttributes());
            attrs.put(TextAttribute.UNDERLINE, TextAttribute.UNDERLINE_ON);
            link.setFont(base.deriveFont(attrs));
            link.setForeground(accentColor);
            link.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            link.addMouseListener(new MouseAdapter() {
                @Override
                public void mouseClicked(MouseEvent e) {
                    onClick.run();
                }

                @Override
                public void mouseEntered(MouseEvent e) {
                    link.setForeground(accentColor.darker());
                }

                @Override
                public void mouseExited(MouseEvent e) {
                    link.setForeground(accentColor);
                }
            });
        } else {
            link.setFont(base);
        }
        return link;
    }

    private JPanel buildWebBreadcrumbs(String activeStep) {
        JPanel crumbs = new JPanel(new FlowLayout(FlowLayout.LEFT, 6, 4));
        crumbs.add(createWebLink("БрГТУ (Все факультеты)", "FACULTIES".equals(activeStep), () -> {
            selectedFaculty = null;
            selectedCourse = null;
            selectedSpecialty = null;
            rebuildFacultiesScreen();
            navLayout.show(navCards, "FACULTIES");
        }));
        if (selectedFaculty != null) {
            crumbs.add(new JLabel(" / "));
            crumbs.add(createWebLink(selectedFaculty, "COURSES".equals(activeStep), () -> {
                selectedCourse = null;
                selectedSpecialty = null;
                rebuildCoursesScreen();
                navLayout.show(navCards, "COURSES");
            }));
        }
        if (selectedCourse != null) {
            crumbs.add(new JLabel(" / "));
            crumbs.add(createWebLink(selectedCourse + " курс", "SPECIALTIES".equals(activeStep), () -> {
                selectedSpecialty = null;
                rebuildSpecialtiesScreen();
                navLayout.show(navCards, "SPECIALTIES");
            }));
        }
        if (selectedSpecialty != null) {
            crumbs.add(new JLabel(" / "));
            crumbs.add(createWebLink(selectedSpecialty, true, null));
        } else if ("GRID".equals(activeStep)) {
            crumbs.add(new JLabel(" / "));
            crumbs.add(createWebLink("Сводная сетка", true, null));
        }
        return crumbs;
    }

    private void rebuildFacultiesScreen() {
        facultiesPanel.removeAll();
        JPanel topBox = new JPanel(new BorderLayout(0, 6));
        topBox.add(buildWebBreadcrumbs("FACULTIES"), BorderLayout.NORTH);
        JLabel title = new JLabel("<html><b>Выберите факультет БрГТУ</b><br>Нажмите на раздел факультета, чтобы перейти к выбору курса и специальности</html>");
        title.setFont(new Font("Segoe UI", Font.PLAIN, currentFontSize + 2));
        topBox.add(title, BorderLayout.CENTER);
        facultiesPanel.add(topBox, BorderLayout.NORTH);

        Set<String> allFacs = new LinkedHashSet<>(BRGTU_FACULTIES);
        for (StudentGroup g : context.getGroups()) {
            if (g.getFaculty() != null && !g.getFaculty().isBlank()) allFacs.add(g.getFaculty());
        }

        JPanel cardsGrid = new JPanel(new GridLayout(0, 2, 16, 16));
        for (String fac : allFacs) {
            long grpCount = context.getGroups().stream().filter(g -> Objects.equals(g.getFaculty(), fac)).count();
            JButton btn = new JButton("<html><b>" + fac + "</b><br><br>Групп в базе: " + grpCount + "</html>");
            btn.setPreferredSize(new Dimension(420, 95));
            btn.setBackground(headerBg);
            btn.setForeground(headerFg);
            btn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            btn.addActionListener(e -> {
                selectedFaculty = fac;
                selectedCourse = null;
                selectedSpecialty = null;
                rebuildCoursesScreen();
                navLayout.show(navCards, "COURSES");
            });
            cardsGrid.add(btn);
        }

        JButton allUnivBtn = new JButton("<html><b>Сводное расписание всего БрГТУ</b><br><br>Все факультеты, курсы и специальности</html>");
        allUnivBtn.setPreferredSize(new Dimension(420, 95));
        allUnivBtn.setBackground(accentColor);
        allUnivBtn.setForeground(Color.WHITE);
        allUnivBtn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        allUnivBtn.addActionListener(e -> {
            selectedFaculty = null;
            selectedCourse = null;
            selectedSpecialty = null;
            openGridForCurrentSelection();
        });
        cardsGrid.add(allUnivBtn);

        JPanel centerWrap = new JPanel(new FlowLayout(FlowLayout.LEFT, 0, 10));
        centerWrap.add(cardsGrid);
        facultiesPanel.add(new JScrollPane(centerWrap), BorderLayout.CENTER);
        facultiesPanel.revalidate();
        facultiesPanel.repaint();
    }

    private void rebuildCoursesScreen() {
        coursesPanel.removeAll();
        JPanel topBox = new JPanel(new BorderLayout(0, 6));
        topBox.add(buildWebBreadcrumbs("COURSES"), BorderLayout.NORTH);
        JLabel title = new JLabel("<html><b>" + selectedFaculty + " — выберите курс</b></html>");
        topBox.add(title, BorderLayout.CENTER);
        coursesPanel.add(topBox, BorderLayout.NORTH);

        int maxCourse = context.getGroups().stream()
                .filter(g -> Objects.equals(g.getFaculty(), selectedFaculty))
                .mapToInt(StudentGroup::getCourse)
                .max().orElse(4);
        maxCourse = Math.max(4, maxCourse);

        JPanel grid = new JPanel(new GridLayout(2, 3, 16, 16));
        for (int c = 1; c <= maxCourse; c++) {
            final int courseNum = c;
            List<StudentGroup> courseGroups = context.getGroups().stream()
                    .filter(g -> Objects.equals(g.getFaculty(), selectedFaculty) && g.getCourse() == courseNum)
                    .toList();
            String preview = courseGroups.isEmpty() ? "Группы пока не добавлены"
                    : String.join(", ", courseGroups.stream().map(StudentGroup::getName).toList());
            JButton cBtn = new JButton("<html><b>" + courseNum + " курс</b><br><br>Групп: " + courseGroups.size()
                    + "<br>" + preview + "</html>");
            cBtn.setPreferredSize(new Dimension(300, 120));
            cBtn.setBackground(headerBg);
            cBtn.setForeground(headerFg);
            cBtn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            cBtn.addActionListener(e -> {
                selectedCourse = courseNum;
                selectedSpecialty = null;
                rebuildSpecialtiesScreen();
                navLayout.show(navCards, "SPECIALTIES");
            });
            grid.add(cBtn);
        }

        JButton allCoursesBtn = new JButton("<html><b>Все курсы факультета</b><br><br>Открыть сводную сетку факультета</html>");
        allCoursesBtn.setPreferredSize(new Dimension(300, 120));
        allCoursesBtn.setBackground(accentColor);
        allCoursesBtn.setForeground(Color.WHITE);
        allCoursesBtn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        allCoursesBtn.addActionListener(e -> {
            selectedCourse = null;
            selectedSpecialty = null;
            openGridForCurrentSelection();
        });
        grid.add(allCoursesBtn);

        JPanel centerWrap = new JPanel(new FlowLayout(FlowLayout.LEFT, 0, 15));
        centerWrap.add(grid);
        coursesPanel.add(centerWrap, BorderLayout.CENTER);
        coursesPanel.revalidate();
        coursesPanel.repaint();
    }

    private void rebuildSpecialtiesScreen() {
        specialtiesPanel.removeAll();
        JPanel topBox = new JPanel(new BorderLayout(0, 6));
        topBox.add(buildWebBreadcrumbs("SPECIALTIES"), BorderLayout.NORTH);
        JLabel title = new JLabel("<html><b>" + selectedFaculty + " (" + selectedCourse + " курс) — выберите специальность</b></html>");
        topBox.add(title, BorderLayout.CENTER);
        specialtiesPanel.add(topBox, BorderLayout.NORTH);

        Set<String> specs = new LinkedHashSet<>();
        for (StudentGroup g : context.getGroups()) {
            if (Objects.equals(g.getFaculty(), selectedFaculty) && g.getCourse() == selectedCourse) {
                String sp = (g.getSpecialty() != null && !g.getSpecialty().isBlank()) ? g.getSpecialty() : "Общая специальность";
                specs.add(sp);
            }
        }

        JPanel grid = new JPanel(new GridLayout(0, 2, 16, 16));
        for (String spec : specs) {
            List<StudentGroup> specGroups = context.getGroups().stream()
                    .filter(g -> Objects.equals(g.getFaculty(), selectedFaculty)
                            && g.getCourse() == selectedCourse
                            && Objects.equals(g.getSpecialty() != null ? g.getSpecialty() : "Общая специальность", spec))
                    .toList();
            String grpNames = String.join(", ", specGroups.stream().map(StudentGroup::getName).toList());
            JButton sBtn = new JButton("<html><b>" + spec + "</b><br><br>Группы: " + grpNames + "</html>");
            sBtn.setPreferredSize(new Dimension(420, 105));
            sBtn.setBackground(headerBg);
            sBtn.setForeground(headerFg);
            sBtn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            sBtn.addActionListener(e -> {
                selectedSpecialty = spec;
                openGridForCurrentSelection();
            });
            grid.add(sBtn);
        }

        JButton allSpecsBtn = new JButton("<html><b>Все специальности " + selectedCourse + " курса</b><br><br>Показать все группы курса на одной сетке</html>");
        allSpecsBtn.setPreferredSize(new Dimension(420, 105));
        allSpecsBtn.setBackground(accentColor);
        allSpecsBtn.setForeground(Color.WHITE);
        allSpecsBtn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        allSpecsBtn.addActionListener(e -> {
            selectedSpecialty = null;
            openGridForCurrentSelection();
        });
        grid.add(allSpecsBtn);

        JPanel centerWrap = new JPanel(new FlowLayout(FlowLayout.LEFT, 0, 15));
        centerWrap.add(grid);
        specialtiesPanel.add(new JScrollPane(centerWrap), BorderLayout.CENTER);
        specialtiesPanel.revalidate();
        specialtiesPanel.repaint();
    }

    private void openGridForCurrentSelection() {
        breadcrumbPanel.removeAll();
        breadcrumbPanel.add(buildWebBreadcrumbs("GRID"));
        breadcrumbPanel.revalidate();
        breadcrumbPanel.repaint();
        updateFilterBoxes();
        refreshGrid();
        navLayout.show(navCards, "GRID");
    }

    // ==================== ЭКРАН СЕТКИ РАСПИСАНИЯ ====================
    private JPanel createScheduleTab() {
        JPanel panel = new JPanel(new BorderLayout(6, 6));
        panel.setBorder(new EmptyBorder(6, 10, 8, 10));

        breadcrumbPanel = new JPanel(new FlowLayout(FlowLayout.LEFT, 0, 0));
        breadcrumbPanel.add(buildWebBreadcrumbs("GRID"));

        JPanel topBar = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 4));

        groupFilterBox = new JComboBox<>();
        groupFilterBox.addActionListener(e -> refreshGrid());

        teacherFilterBox = new JComboBox<>();
        teacherFilterBox.addActionListener(e -> refreshGrid());

        typeFilterBox = new JComboBox<>(new String[]{"Все типы пар", "Только Лекции", "Только Практики", "Только Лабораторные"});
        typeFilterBox.addActionListener(e -> refreshGrid());

        autoBtn = new JButton("Автосоставление");
        autoBtn.setBackground(accentColor);
        autoBtn.setForeground(Color.WHITE);
        autoBtn.setFont(new Font("Segoe UI", Font.BOLD, currentFontSize));
        autoBtn.addActionListener(e -> {
            if (context.getSubjects().isEmpty()) {
                JOptionPane.showMessageDialog(this, "Сначала добавьте учебную нагрузку во вкладке «Справочники -> Учебная нагрузка»!");
                return;
            }
            boolean ok = generator.autoGenerate(context, settings);
            refreshGrid();
            if (!ok) {
                JOptionPane.showMessageDialog(this, "Не удалось расставить все пары без конфликтов. Проверьте ограничения.");
            }
        });

        JButton clearUnpinnedBtn = new JButton("Очистить незакреплённые");
        clearUnpinnedBtn.setToolTipText("Удалить все пары, кроме жёстко закреплённых (📌)");
        clearUnpinnedBtn.addActionListener(e -> {
            int before = context.getLessons().size();
            context.getLessons().removeIf(l -> !l.isPinned());
            int removed = before - context.getLessons().size();
            context.addLog("Сетка", "Очищены незакреплённые пары (удалено: " + removed + ")");
            refreshGrid();
        });

        JButton clearAllBtn = new JButton("Очистить всё");
        clearAllBtn.addActionListener(e -> {
            context.getLessons().clear();
            context.addLog("Сетка", "Полная очистка расписания");
            refreshGrid();
        });

        topBar.add(new JLabel("Группа:"));
        topBar.add(groupFilterBox);
        topBar.add(new JLabel("Препод:"));
        topBar.add(teacherFilterBox);
        topBar.add(typeFilterBox);
        topBar.add(autoBtn);
        topBar.add(clearUnpinnedBtn);
        topBar.add(clearAllBtn);

        sheetHeaderLabel = new JLabel("РАСПИСАНИЕ ЗАНЯТИЙ", SwingConstants.CENTER);
        sheetHeaderLabel.setFont(new Font("Segoe UI", Font.BOLD, currentFontSize + 3));
        sheetHeaderLabel.setBorder(new EmptyBorder(4, 0, 4, 0));

        JPanel northContainer = new JPanel(new BorderLayout());
        northContainer.add(breadcrumbPanel, BorderLayout.NORTH);
        northContainer.add(topBar, BorderLayout.CENTER);
        northContainer.add(sheetHeaderLabel, BorderLayout.SOUTH);

        gridContainer = new JPanel();
        gridScrollPane = new JScrollPane(gridContainer);
        gridScrollPane.getVerticalScrollBar().setUnitIncrement(32);
        gridScrollPane.getHorizontalScrollBar().setUnitIncrement(32);
        gridScrollPane.addMouseWheelListener(e -> {
            if (e.isControlDown()) {
                int cur = (int) Math.round(zoomFactor * 100);
                setZoomPercent(e.getWheelRotation() < 0 ? cur + 8 : cur - 8);
                e.consume();
            }
        });

        panel.add(northContainer, BorderLayout.NORTH);
        panel.add(gridScrollPane, BorderLayout.CENTER);
        return panel;
    }

    private void updateFilterBoxes() {
        if (groupFilterBox == null || teacherFilterBox == null) return;
        groupFilterBox.removeAllItems();
        groupFilterBox.addItem("Все группы раздела");
        for (StudentGroup g : getGroupsForCurrentSelection()) {
            groupFilterBox.addItem(g.getName());
        }
        teacherFilterBox.removeAllItems();
        teacherFilterBox.addItem("Все преподаватели");
        for (Teacher t : context.getTeachers()) {
            teacherFilterBox.addItem(t.getFullName());
        }
    }

    private List<StudentGroup> getGroupsForCurrentSelection() {
        List<StudentGroup> res = new ArrayList<>();
        for (StudentGroup g : context.getGroups()) {
            if (selectedFaculty != null && !Objects.equals(g.getFaculty(), selectedFaculty)) continue;
            if (selectedCourse != null && g.getCourse() != selectedCourse) continue;
            if (selectedSpecialty != null && !Objects.equals(g.getSpecialty(), selectedSpecialty)) continue;
            res.add(g);
        }
        return res;
    }

    private List<Lesson> getAllFilteredLessons() {
        List<Lesson> res = new ArrayList<>();
        String selGroup = groupFilterBox != null && groupFilterBox.getSelectedItem() != null
                ? groupFilterBox.getSelectedItem().toString() : "Все группы раздела";
        String selTeacher = teacherFilterBox != null && teacherFilterBox.getSelectedItem() != null
                ? teacherFilterBox.getSelectedItem().toString() : "Все преподаватели";
        String selType = typeFilterBox != null && typeFilterBox.getSelectedItem() != null
                ? typeFilterBox.getSelectedItem().toString() : "Все типы пар";

        for (Lesson l : context.getLessons()) {
            Subject s = findSubject(l.getSubjectId());
            if (s == null) continue;
            StudentGroup g = findGroup(s.getGroupId());
            Teacher t = findTeacher(s.getTeacherId());

            if (selectedFaculty != null && (g == null || !Objects.equals(g.getFaculty(), selectedFaculty))) continue;
            if (selectedCourse != null && (g == null || g.getCourse() != selectedCourse)) continue;
            if (selectedSpecialty != null && (g == null || !Objects.equals(g.getSpecialty(), selectedSpecialty))) continue;
            if (!"Все группы раздела".equals(selGroup) && (g == null || !selGroup.equals(g.getName()))) continue;
            if (!"Все преподаватели".equals(selTeacher) && (t == null || !selTeacher.equals(t.getFullName()))) continue;
            if ("Только Лекции".equals(selType) && s.getType() != LessonType.LECTURE) continue;
            if ("Только Практики".equals(selType) && s.getType() != LessonType.PRACTICE) continue;
            if ("Только Лабораторные".equals(selType) && s.getType() != LessonType.LAB) continue;
            res.add(l);
        }
        return res;
    }

    public void refreshGrid() {
        if (gridContainer == null) return;
        gridContainer.removeAll();

        String selGroup = groupFilterBox != null && groupFilterBox.getSelectedItem() != null
                ? groupFilterBox.getSelectedItem().toString() : "Все группы раздела";
        String selTeacher = teacherFilterBox != null && teacherFilterBox.getSelectedItem() != null
                ? teacherFilterBox.getSelectedItem().toString() : "Все преподаватели";

        List<Conflict> conflicts = validator.validate(context, settings);
        Map<String, String> errorMap = new HashMap<>();
        for (Conflict c : conflicts) errorMap.merge(c.getLessonId(), c.getMessage(), (a, b) -> a + "\n• " + b);

        List<Lesson> visibleLessons = getAllFilteredLessons();
        long visibleConflicts = visibleLessons.stream().filter(l -> errorMap.containsKey(l.getId())).count();
        long pinnedCount = visibleLessons.stream().filter(Lesson::isPinned).count();

        if (statusLabel != null) {
            statusLabel.setText(String.format("Показано пар: %d (закреплено: %d) | Конфликтов: %d",
                    visibleLessons.size(), pinnedCount, visibleConflicts));
            statusLabel.setForeground(visibleConflicts > 0 ? new Color(220, 38, 38) : accentColor);
        }

        List<StudentGroup> sectionGroups = getGroupsForCurrentSelection();
        boolean isSingleGroupOrTeacherMode = !"Все группы раздела".equals(selGroup)
                || !"Все преподаватели".equals(selTeacher)
                || sectionGroups.isEmpty();

        if (isSingleGroupOrTeacherMode) {
            String targetName = !"Все группы раздела".equals(selGroup) ? "группы " + selGroup
                    : (!"Все преподаватели".equals(selTeacher) ? "преподавателя " + selTeacher : "");
            sheetHeaderLabel.setText("РАСПИСАНИЕ ЗАНЯТИЙ " + (selectedFaculty != null ? selectedFaculty.toUpperCase() : "БрГТУ") + " — " + targetName);
            buildSingleGroupDayGrid(visibleLessons, errorMap, selGroup);
        } else {
            String subTitle = selectedSpecialty != null ? selectedSpecialty
                    : (selectedCourse != null ? selectedCourse + " КУРС" : "ВСЕ КУРСЫ");
            sheetHeaderLabel.setText("РАСПИСАНИЕ ЗАНЯТИЙ: " + (selectedFaculty != null ? selectedFaculty.toUpperCase() : "БрГТУ") + " (" + subTitle + ")");
            buildCourseMatrixGrid(sectionGroups, visibleLessons, errorMap);
        }

        gridContainer.revalidate();
        gridContainer.repaint();
    }

    // ==================== РЕЖИМ 1: СВОДНАЯ СЕТКА РАЗДЕЛА ====================
    private void buildCourseMatrixGrid(List<StudentGroup> groups, List<Lesson> visibleLessons, Map<String, String> errorMap) {
        int daysCount = settings.isSaturdayEnabled() ? 6 : 5;
        int lessonsPerDay = settings.getMaxLessonsPerDay();
        gridContainer.setLayout(new GridBagLayout());
        GridBagConstraints gbc = new GridBagConstraints();
        gbc.fill = GridBagConstraints.BOTH;
        gbc.weightx = 1.0;
        gbc.weighty = 1.0;
        gbc.insets = new Insets(1, 1, 1, 1);

        int scaledFontSize = Math.max(9, (int) Math.round(currentFontSize * zoomFactor));
        int cellMinW = (int) Math.round(150 * zoomFactor);
        int cellMinH = (int) Math.round(64 * zoomFactor);

        addHeaderCell(gbc, 0, 0, 1, "День", scaledFontSize, 55);
        addHeaderCell(gbc, 1, 0, 1, "Время / Пара", scaledFontSize, 95);
        for (int gIdx = 0; gIdx < groups.size(); gIdx++) {
            StudentGroup grp = groups.get(gIdx);
            String colTitle = "<html><b>" + grp.getCourse() + " курс</b><br>" + grp.getName() + "</html>";
            addHeaderCell(gbc, 2 + gIdx, 0, 1, colTitle, scaledFontSize, cellMinW);
        }

        String[] dayNamesShort = {"", "П О Н Е Д Е Л Ь Н И К", "В Т О Р Н И К", "С Р Е Д А", "Ч Е Т В Е Р Г", "П Я Т Н И Ц А", "С У Б Б О Т А"};
        int currentRow = 1;
        for (int day = 1; day <= daysCount; day++) {
            gbc.gridx = 0;
            gbc.gridy = currentRow;
            gbc.gridwidth = 1;
            gbc.gridheight = lessonsPerDay;
            gbc.weightx = 0.2;

            StringBuilder verticalDay = new StringBuilder("<html><div style='text-align:center'>");
            for (String ch : dayNamesShort[day].split(" ")) {
                verticalDay.append(ch).append("<br>");
            }
            verticalDay.append("</div></html>");
            JLabel dayLbl = new JLabel(verticalDay.toString(), SwingConstants.CENTER);
            dayLbl.setOpaque(true);
            dayLbl.setBackground(headerBg);
            dayLbl.setForeground(headerFg);
            dayLbl.setFont(new Font("Segoe UI", Font.BOLD, Math.max(9, scaledFontSize - 1)));
            dayLbl.setBorder(BorderFactory.createLineBorder(accentColor, 1));
            gridContainer.add(dayLbl, gbc);
            gbc.gridheight = 1;

            gbc.weightx = 1.0;
            for (int num = 1; num <= lessonsPerDay; num++) {
                gbc.gridx = 1;
                gbc.gridy = currentRow;
                gbc.weightx = 0.4;
                String time = settings.getBellSchedule().getOrDefault(num, "");
                JLabel timeLbl = new JLabel("<html><center>" + time + "<br>" + num + "</center></html>", SwingConstants.CENTER);
                timeLbl.setOpaque(true);
                timeLbl.setBackground(headerBg);
                timeLbl.setForeground(headerFg);
                timeLbl.setFont(new Font("Segoe UI", Font.PLAIN, Math.max(9, scaledFontSize - 1)));
                timeLbl.setBorder(BorderFactory.createLineBorder(new Color(195, 195, 210)));
                gridContainer.add(timeLbl, gbc);

                gbc.weightx = 1.0;
                for (int gIdx = 0; gIdx < groups.size(); gIdx++) {
                    StudentGroup grp = groups.get(gIdx);
                    gbc.gridx = 2 + gIdx;
                    gbc.gridy = currentRow;

                    List<Lesson> slotLessons = new ArrayList<>();
                    for (Lesson l : visibleLessons) {
                        if (l.getDayOfWeek() == day && l.getLessonNumber() == num) {
                            Subject s = findSubject(l.getSubjectId());
                            if (s != null && Objects.equals(s.getGroupId(), grp.getId())) {
                                slotLessons.add(l);
                            }
                        }
                    }
                    JPanel cell = buildSmartSlotCell(slotLessons, errorMap, day, num, grp.getId(), scaledFontSize, true);
                    cell.setPreferredSize(new Dimension(cellMinW, cellMinH));
                    cell.setBorder(BorderFactory.createLineBorder(new Color(205, 205, 220)));
                    gridContainer.add(cell, gbc);
                }
                currentRow++;
            }
        }
    }

    private void addHeaderCell(GridBagConstraints gbc, int x, int y, int height, String text, int fontSize, int minW) {
        gbc.gridx = x;
        gbc.gridy = y;
        gbc.gridwidth = 1;
        gbc.gridheight = height;
        JLabel lbl = new JLabel(text, SwingConstants.CENTER);
        lbl.setOpaque(true);
        lbl.setBackground(headerBg);
        lbl.setForeground(headerFg);
        lbl.setFont(new Font("Segoe UI", Font.BOLD, fontSize));
        lbl.setPreferredSize(new Dimension(minW, 42));
        lbl.setBorder(BorderFactory.createLineBorder(accentColor, 1));
        gridContainer.add(lbl, gbc);
    }

    // ==================== РЕЖИМ 2: СЕТКА ДЛЯ ОДНОЙ ВЫБРАННОЙ ГРУППЫ ====================
    private void buildSingleGroupDayGrid(List<Lesson> visibleLessons, Map<String, String> errorMap, String selGroupName) {
        int daysCount = settings.isSaturdayEnabled() ? 6 : 5;
        int rowsCount = settings.getMaxLessonsPerDay();
        gridContainer.setLayout(new GridLayout(rowsCount + 1, daysCount + 1, gridGap, gridGap));

        int scaledFontSize = Math.max(9, (int) Math.round(currentFontSize * zoomFactor));
        int cellMinW = (int) Math.round(165 * zoomFactor);
        int cellMinH = (int) Math.round(86 * zoomFactor);

        String preselectedGroupId = context.getGroups().stream()
                .filter(g -> g.getName().equals(selGroupName))
                .map(StudentGroup::getId).findFirst().orElse(null);

        String[] dayNames = {"Пара / Время", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
        for (int c = 0; c <= daysCount; c++) {
            JLabel lbl = new JLabel(dayNames[c], SwingConstants.CENTER);
            lbl.setOpaque(true);
            lbl.setBackground(headerBg);
            lbl.setForeground(headerFg);
            lbl.setFont(new Font("Segoe UI", Font.BOLD, scaledFontSize + 1));
            lbl.setBorder(BorderFactory.createLineBorder(accentColor, 1));
            gridContainer.add(lbl);
        }

        for (int num = 1; num <= rowsCount; num++) {
            String time = settings.getBellSchedule().getOrDefault(num, "");
            JLabel timeLbl = new JLabel("<html><center>" + num + " пара<br>" + time + "</center></html>", SwingConstants.CENTER);
            timeLbl.setOpaque(true);
            timeLbl.setBackground(headerBg);
            timeLbl.setForeground(headerFg);
            timeLbl.setFont(new Font("Segoe UI", Font.PLAIN, scaledFontSize));
            timeLbl.setBorder(BorderFactory.createLineBorder(new Color(200, 200, 215)));
            gridContainer.add(timeLbl);

            for (int day = 1; day <= daysCount; day++) {
                List<Lesson> cellLessons = new ArrayList<>();
                for (Lesson l : visibleLessons) {
                    if (l.getDayOfWeek() == day && l.getLessonNumber() == num) cellLessons.add(l);
                }
                JPanel cell = buildSmartSlotCell(cellLessons, errorMap, day, num, preselectedGroupId, scaledFontSize, false);
                cell.setPreferredSize(new Dimension(cellMinW, cellMinH));
                cell.setBorder(BorderFactory.createLineBorder(new Color(210, 210, 225)));
                gridContainer.add(cell);
            }
        }
    }

    // ==================== УМНАЯ ЯЧЕЙКА + КАРТОЧКА ПАРЫ (п. 1, п. 9) ====================
    private JPanel buildSmartSlotCell(List<Lesson> slotLessons, Map<String, String> errorMap, int day, int num, String groupIdHint, int fontSize, boolean compactMatrix) {
        if (slotLessons.isEmpty()) {
            JPanel cell = new JPanel(new BorderLayout());
            cell.setBackground(cardBg);
            cell.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            cell.setToolTipText("Свободный слот. Кликните, чтобы назначить пару.");
            cell.addMouseListener(new MouseAdapter() {
                @Override public void mouseEntered(MouseEvent e) { cell.setBackground(isDarkTheme ? cardBg.brighter() : headerBg); }
                @Override public void mouseExited(MouseEvent e) { cell.setBackground(cardBg); }
                @Override public void mouseClicked(MouseEvent e) { openSlotDialog(day, num, groupIdHint); }
            });
            return cell;
        }

        boolean hasWeekSplit = slotLessons.stream().anyMatch(l -> l.getWeekType() == WeekType.UPPER || l.getWeekType() == WeekType.LOWER);
        if (hasWeekSplit) {
            JPanel splitCell = new JPanel(new GridLayout(2, 1, 1, 1));
            splitCell.setBackground(new Color(180, 180, 195));

            List<Lesson> upperLessons = slotLessons.stream().filter(l -> l.getWeekType() == WeekType.UPPER || l.getWeekType() == WeekType.BOTH).toList();
            List<Lesson> lowerLessons = slotLessons.stream().filter(l -> l.getWeekType() == WeekType.LOWER || l.getWeekType() == WeekType.BOTH).toList();

            splitCell.add(buildHalfWeekPanel(upperLessons, "Верх:", errorMap, day, num, groupIdHint, fontSize, compactMatrix));
            splitCell.add(buildHalfWeekPanel(lowerLessons, "Низ:", errorMap, day, num, groupIdHint, fontSize, compactMatrix));
            return splitCell;
        } else {
            JPanel cell = new JPanel(new GridLayout(slotLessons.size(), 1, 1, 1));
            for (Lesson l : slotLessons) {
                cell.add(buildSingleLessonCard(l, null, errorMap, day, num, groupIdHint, fontSize, compactMatrix));
            }
            return cell;
        }
    }

    private JPanel buildHalfWeekPanel(List<Lesson> halfLessons, String halfLabel, Map<String, String> errorMap, int day, int num, String groupIdHint, int fontSize, boolean compactMatrix) {
        if (halfLessons.isEmpty()) {
            JPanel emptyHalf = new JPanel(new BorderLayout());
            emptyHalf.setBackground(cardBg);
            emptyHalf.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            JLabel lbl = new JLabel("<html><i>" + halfLabel + " свободно (+)</i></html>");
            lbl.setBorder(new EmptyBorder(1, 5, 1, 5));
            emptyHalf.add(lbl, BorderLayout.CENTER);
            emptyHalf.addMouseListener(new MouseAdapter() {
                @Override public void mouseEntered(MouseEvent e) { emptyHalf.setBackground(isDarkTheme ? cardBg.brighter() : headerBg); }
                @Override public void mouseExited(MouseEvent e) { emptyHalf.setBackground(cardBg); }
                @Override public void mouseClicked(MouseEvent e) { openSlotDialog(day, num, groupIdHint); }
            });
            return emptyHalf;
        }
        JPanel box = new JPanel(new GridLayout(halfLessons.size(), 1, 1, 1));
        for (Lesson l : halfLessons) {
            box.add(buildSingleLessonCard(l, halfLabel, errorMap, day, num, groupIdHint, fontSize, compactMatrix));
        }
        return box;
    }

    private JPanel buildSingleLessonCard(Lesson l, String halfPrefix, Map<String, String> errorMap, int day, int num, String groupIdHint, int fontSize, boolean compactMatrix) {
        JPanel p = new JPanel(new BorderLayout());
        p.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));

        Subject s = findSubject(l.getSubjectId());
        Room r = findRoom(l.getRoomId());
        StudentGroup g = s != null ? findGroup(s.getGroupId()) : null;
        Teacher t = s != null ? findTeacher(s.getTeacherId()) : null;

        String subgroupTag = "";
        if (s != null && s.getSubgroupId() != null && g != null) {
            String sgName = g.getSubgroups().stream()
                    .filter(sg -> sg.getId().equals(s.getSubgroupId()))
                    .map(Subgroup::getName).findFirst().orElse("Подгр.");
            subgroupTag = " [" + sgName + "]";
        }
        String pinTag = l.isPinned() ? "📌 " : "";
        String streamTag = (s != null && s.getStreamId() != null) ? " [Поток: " + s.getStreamId() + "]" : "";
        String prefixHtml = (halfPrefix != null) ? "<i>" + halfPrefix + "</i> " : "";

        String text;
        if (compactMatrix) {
            text = "<html>" + pinTag + prefixHtml + "<b>" + (s != null ? s.getName() : "?") + "</b>" + subgroupTag + streamTag + "<br>"
                    + "<span style='font-size:" + Math.max(8, fontSize - 2) + "px'>" + (t != null ? t.getFullName() : "") + " • а." + (r != null ? r.getNumber() : "?") + "</span></html>";
        } else {
            text = "<html>" + pinTag + prefixHtml + "<b>" + (s != null ? s.getName() : "?") + "</b>" + subgroupTag + streamTag + "<br>"
                    + (g != null ? g.getName() : "") + " • а." + (r != null ? r.getNumber() : "?") + "</html>";
        }

        StringBuilder tooltip = new StringBuilder("<html>");
        tooltip.append("<b>").append(s != null ? s.getName() : "?").append("</b> (").append(s != null ? s.getType() : "").append(")<br>")
                .append("Статус: ").append(l.isPinned() ? "Жёстко закреплена (📌)" : "Обычная (подвижная)").append("<br>")
                .append("Режим: ").append(l.getWeekType() == WeekType.BOTH ? "Каждую неделю" : (l.getWeekType() == WeekType.UPPER ? "Верхняя неделя" : "Нижняя неделя")).append("<br>")
                .append("Преподаватель: ").append(t != null ? t.getFullName() : "—").append("<br>")
                .append("Группа: ").append(g != null ? g.getName() : "—").append(subgroupTag).append("<br>")
                .append("Поток: ").append((s != null && s.getStreamId() != null) ? s.getStreamId() : "Нет").append("<br>")
                .append("Аудитория: ").append(r != null ? r.getNumber() + " (" + r.getCategory() + ", мест: " + r.getCapacity() + ")" : "—").append("<br>");

        boolean hasError = errorMap.containsKey(l.getId());
        if (hasError) {
            tooltip.append("<br><span style='color:red'><b>КОНФЛИКТ:</b><br>• ").append(errorMap.get(l.getId())).append("</span><br>");
        }
        tooltip.append("<br><i>Кликните, чтобы добавить, закрепить или удалить пару</i></html>");

        JLabel lbl = new JLabel(text);
        lbl.setFont(new Font("Segoe UI", Font.PLAIN, Math.max(9, fontSize - 1)));
        lbl.setBorder(new EmptyBorder(2, 5, 2, 5));
        p.add(lbl, BorderLayout.CENTER);
        p.setToolTipText(tooltip.toString());

        if (hasError) {
            p.setBackground(isDarkTheme ? new Color(127, 29, 29) : new Color(254, 226, 226));
            p.setBorder(BorderFactory.createMatteBorder(0, 4, 0, 0, new Color(220, 38, 38)));
        } else if (!isDarkTheme && s != null) {
            if (s.getType() == LessonType.LECTURE) {
                p.setBackground(new Color(239, 246, 255));
                p.setBorder(BorderFactory.createMatteBorder(0, 4, 0, 0, new Color(59, 130, 246)));
            } else if (s.getType() == LessonType.LAB) {
                p.setBackground(new Color(245, 243, 255));
                p.setBorder(BorderFactory.createMatteBorder(0, 4, 0, 0, new Color(139, 92, 246)));
            } else {
                p.setBackground(new Color(240, 253, 244));
                p.setBorder(BorderFactory.createMatteBorder(0, 4, 0, 0, new Color(16, 185, 129)));
            }
        } else {
            p.setBackground(cardBg);
        }

        Color baseColor = p.getBackground();
        p.addMouseListener(new MouseAdapter() {
            @Override public void mouseEntered(MouseEvent e) { p.setBackground(isDarkTheme ? baseColor.brighter() : baseColor.darker()); }
            @Override public void mouseExited(MouseEvent e) { p.setBackground(baseColor); }
            @Override public void mouseClicked(MouseEvent e) { openSlotDialog(day, num, groupIdHint); }
        });
        return p;
    }

    // ==================== ДИАЛОГ СЛОТА С ЖЁСТКОЙ ФИКСАЦИЕЙ (п. 1) ====================
    private void openSlotDialog(int day, int num, String groupIdHint) {
        if (context.getSubjects().isEmpty() || settings.getRooms().isEmpty()) {
            JOptionPane.showMessageDialog(this, "Сначала добавьте учебную нагрузку и аудитории во вкладке «Справочники»!");
            return;
        }

        String[] options = {"Добавить пару в слот", "Переключить закрепление (📌)", "Удалить пары из слота", "Отмена"};
        int choice = JOptionPane.showOptionDialog(this, "День " + day + ", пара " + num, "Управление слотом",
                JOptionPane.DEFAULT_OPTION, JOptionPane.QUESTION_MESSAGE, null, options, options[0]);

        if (choice == 1) {
            for (Lesson l : context.getLessons()) {
                if (l.getDayOfWeek() == day && l.getLessonNumber() == num) {
                    Subject s = findSubject(l.getSubjectId());
                    if (groupIdHint == null || (s != null && Objects.equals(s.getGroupId(), groupIdHint))) {
                        l.setPinned(!l.isPinned());
                        context.addLog("Фиксация", (l.isPinned() ? "Закреплена" : "Откреплена") + " пара (день " + day + ", пара " + num + ")");
                    }
                }
            }
            refreshGrid();
        } else if (choice == 2) {
            if (groupIdHint != null) {
                context.getLessons().removeIf(l -> l.getDayOfWeek() == day && l.getLessonNumber() == num
                        && findSubject(l.getSubjectId()) != null && Objects.equals(findSubject(l.getSubjectId()).getGroupId(), groupIdHint));
            } else {
                context.getLessons().removeIf(l -> l.getDayOfWeek() == day && l.getLessonNumber() == num);
            }
            context.addLog("Сетка", "Удалены пары из слота (день " + day + ", пара " + num + ")");
            refreshGrid();
        } else if (choice == 0) {
            List<Subject> candidateSubjects = new ArrayList<>();
            for (Subject s : context.getSubjects()) {
                if (groupIdHint != null && !Objects.equals(s.getGroupId(), groupIdHint)) continue;
                candidateSubjects.add(s);
            }
            if (candidateSubjects.isEmpty()) candidateSubjects.addAll(context.getSubjects());

            JComboBox<String> subjBox = new JComboBox<>();
            for (Subject s : candidateSubjects) {
                StudentGroup g = findGroup(s.getGroupId());
                String sgInfo = "";
                if (s.getSubgroupId() != null && g != null) {
                    sgInfo = " [" + g.getSubgroups().stream().filter(sg -> sg.getId().equals(s.getSubgroupId())).map(Subgroup::getName).findFirst().orElse("Подгр.") + "]";
                }
                String streamInfo = s.getStreamId() != null ? " [Поток: " + s.getStreamId() + "]" : "";
                subjBox.addItem(s.getName() + " (" + (g != null ? g.getName() : "?") + sgInfo + streamInfo + ")");
            }

            List<Room> roomsList = new ArrayList<>(settings.getRooms());
            JComboBox<String> roomBox = new JComboBox<>();
            for (Room r : roomsList) {
                roomBox.addItem("ауд. " + r.getNumber() + " [" + r.getCategory() + ", мест: " + r.getCapacity() + "]");
            }

            String[] weekModes = {
                    "BOTH: Каждую неделю (целая ячейка)",
                    "UPPER: Верхняя неделя (делит ячейку)",
                    "LOWER: Нижняя неделя (делит ячейку)"
            };
            JComboBox<String> weekBox = new JComboBox<>(weekModes);
            JCheckBox pinCheck = new JCheckBox("Жёстко закрепить пару (не двигать при автосоставлении)", true);

            Runnable syncWeekFromSubject = () -> {
                int idx = subjBox.getSelectedIndex();
                if (idx >= 0 && idx < candidateSubjects.size()) {
                    WeekType pref = candidateSubjects.get(idx).getPreferredWeekType();
                    if (pref == WeekType.UPPER) weekBox.setSelectedIndex(1);
                    else if (pref == WeekType.LOWER) weekBox.setSelectedIndex(2);
                    else weekBox.setSelectedIndex(0);
                }
            };
            syncWeekFromSubject.run();
            subjBox.addActionListener(ev -> syncWeekFromSubject.run());

            JPanel form = new JPanel(new GridLayout(4, 2, 6, 6));
            form.add(new JLabel("Учебная нагрузка:")); form.add(subjBox);
            form.add(new JLabel("Аудитория:")); form.add(roomBox);
            form.add(new JLabel("Неделя:")); form.add(weekBox);
            form.add(new JLabel("Фиксация:")); form.add(pinCheck);

            if (JOptionPane.showConfirmDialog(this, form, "Новая пара в слот", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION) {
                int sIdx = subjBox.getSelectedIndex();
                int rIdx = roomBox.getSelectedIndex();
                if (sIdx < 0 || rIdx < 0) return;
                Subject chosenSubj = candidateSubjects.get(sIdx);
                String roomId = roomsList.get(rIdx).getId();
                WeekType wt = WeekType.valueOf(weekBox.getSelectedItem().toString().split(":")[0]);
                boolean isPinned = pinCheck.isSelected();

                if (chosenSubj.getStreamId() != null && !chosenSubj.getStreamId().isBlank()) {
                    String stId = chosenSubj.getStreamId();
                    for (Subject stSubj : context.getSubjects()) {
                        if (Objects.equals(stSubj.getStreamId(), stId)) {
                            context.getLessons().add(new Lesson(UUID.randomUUID().toString(), stSubj.getId(), roomId, day, num, wt, isPinned));
                        }
                    }
                    context.addLog("Сетка", "Назначена потоковая пара «" + chosenSubj.getName() + "» (поток " + stId + ", день " + day + ", пара " + num + ")");
                } else {
                    context.getLessons().add(new Lesson(UUID.randomUUID().toString(), chosenSubj.getId(), roomId, day, num, wt, isPinned));
                    context.addLog("Сетка", "Назначена пара «" + chosenSubj.getName() + "» (день " + day + ", пара " + num + (isPinned ? ", закреплена" : "") + ")");
                }
                refreshGrid();
            }
        }
    }

    // ==================== ОТДЕЛЬНАЯ ВКЛАДКА ЭКСПОРТА ====================
    private JPanel createExportTab() {
        JPanel wrapper = new JPanel(new BorderLayout());
        wrapper.setBorder(new EmptyBorder(24, 28, 24, 28));

        JPanel card = new JPanel(new GridBagLayout());
        card.setBorder(BorderFactory.createCompoundBorder(
                BorderFactory.createLineBorder(accentColor, 1),
                new EmptyBorder(20, 24, 20, 24)
        ));
        GridBagConstraints gbc = new GridBagConstraints();
        gbc.insets = new Insets(10, 10, 10, 10);
        gbc.anchor = GridBagConstraints.WEST;
        gbc.fill = GridBagConstraints.HORIZONTAL;

        JLabel title = new JLabel("Экспорт расписания и формирование отчётов");
        title.setFont(new Font("Segoe UI", Font.BOLD, currentFontSize + 4));
        title.setForeground(accentColor);

        String[] scopes = {
                "Текущая открытая выборка (с учётом фильтров сетки)",
                "Сводное расписание всего университета (БрГТУ)",
                "По выбранному факультету",
                "По конкретной группе",
                "По конкретному преподавателю"
        };
        JComboBox<String> scopeBox = new JComboBox<>(scopes);

        JComboBox<String> targetEntityBox = new JComboBox<>();
        targetEntityBox.setEnabled(false);

        JTextField docTitleField = new JTextField("Расписание учебных занятий БрГТУ", 32);

        scopeBox.addActionListener(e -> {
            int idx = scopeBox.getSelectedIndex();
            targetEntityBox.removeAllItems();
            if (idx == 2) {
                targetEntityBox.setEnabled(true);
                Set<String> facs = new LinkedHashSet<>(BRGTU_FACULTIES);
                for (StudentGroup g : context.getGroups()) {
                    if (g.getFaculty() != null && !g.getFaculty().isBlank()) facs.add(g.getFaculty());
                }
                for (String f : facs) targetEntityBox.addItem(f);
                docTitleField.setText("Расписание факультета: " + targetEntityBox.getSelectedItem());
            } else if (idx == 3) {
                targetEntityBox.setEnabled(true);
                for (StudentGroup g : context.getGroups()) targetEntityBox.addItem(g.getName());
                docTitleField.setText("Расписание группы: " + targetEntityBox.getSelectedItem());
            } else if (idx == 4) {
                targetEntityBox.setEnabled(true);
                for (Teacher t : context.getTeachers()) targetEntityBox.addItem(t.getFullName());
                docTitleField.setText("Расписание преподавателя: " + targetEntityBox.getSelectedItem());
            } else if (idx == 1) {
                targetEntityBox.setEnabled(false);
                docTitleField.setText("Сводное расписание БрГТУ");
            } else {
                targetEntityBox.setEnabled(false);
                docTitleField.setText(sheetHeaderLabel != null ? sheetHeaderLabel.getText() : "Расписание БрГТУ");
            }
        });

        targetEntityBox.addActionListener(e -> {
            if (!targetEntityBox.isEnabled() || targetEntityBox.getSelectedItem() == null) return;
            int idx = scopeBox.getSelectedIndex();
            String val = targetEntityBox.getSelectedItem().toString();
            if (idx == 2) docTitleField.setText("Расписание факультета: " + val);
            else if (idx == 3) docTitleField.setText("Расписание группы: " + val);
            else if (idx == 4) docTitleField.setText("Расписание преподавателя: " + val);
        });

        java.util.function.Supplier<List<Lesson>> lessonsSupplier = () -> {
            int idx = scopeBox.getSelectedIndex();
            if (idx == 0) return getAllFilteredLessons();
            if (idx == 1) return new ArrayList<>(context.getLessons());
            String target = targetEntityBox.getSelectedItem() != null ? targetEntityBox.getSelectedItem().toString() : "";
            List<Lesson> res = new ArrayList<>();
            for (Lesson l : context.getLessons()) {
                Subject s = findSubject(l.getSubjectId());
                if (s == null) continue;
                StudentGroup g = findGroup(s.getGroupId());
                Teacher t = findTeacher(s.getTeacherId());
                if (idx == 2 && g != null && Objects.equals(g.getFaculty(), target)) res.add(l);
                else if (idx == 3 && g != null && Objects.equals(g.getName(), target)) res.add(l);
                else if (idx == 4 && t != null && Objects.equals(t.getFullName(), target)) res.add(l);
            }
            return res;
        };

        JButton exportExcelBtn = new JButton("Выгрузить в Excel (.xlsx)");
        exportExcelBtn.setBackground(new Color(16, 185, 129));
        exportExcelBtn.setForeground(Color.WHITE);
        exportExcelBtn.setFont(new Font("Segoe UI", Font.BOLD, currentFontSize));
        exportExcelBtn.addActionListener(e -> {
            try {
                File out = new File("data/schedule_export.xlsx");
                new ExcelExporter().exportFiltered(context, settings, lessonsSupplier.get(), docTitleField.getText().trim(), out);
                context.addLog("Экспорт", "Выгружен Excel-файл: " + docTitleField.getText().trim());
                openFileAutomatically(out);
            } catch (Exception ex) {
                JOptionPane.showMessageDialog(this, "Ошибка экспорта Excel: " + ex.getMessage());
            }
        });

        JButton exportPdfBtn = new JButton("Выгрузить в PDF (.pdf)");
        exportPdfBtn.setBackground(accentColor);
        exportPdfBtn.setForeground(Color.WHITE);
        exportPdfBtn.setFont(new Font("Segoe UI", Font.BOLD, currentFontSize));
        exportPdfBtn.addActionListener(e -> {
            try {
                File out = new File("data/schedule_export.pdf");
                new PdfExporter().exportFiltered(context, settings, lessonsSupplier.get(), docTitleField.getText().trim(), out);
                context.addLog("Экспорт", "Выгружен PDF-файл: " + docTitleField.getText().trim());
                openFileAutomatically(out);
            } catch (Exception ex) {
                JOptionPane.showMessageDialog(this, "Ошибка экспорта PDF: " + ex.getMessage());
            }
        });

        int row = 0;
        gbc.gridx = 0; gbc.gridy = row++; gbc.gridwidth = 2;
        card.add(title, gbc);

        addFormRow(card, gbc, row++, "Область выгрузки:", scopeBox);
        addFormRow(card, gbc, row++, "Выбор объекта:", targetEntityBox);
        addFormRow(card, gbc, row++, "Заголовок документа:", docTitleField);

        JPanel btnRow = new JPanel(new FlowLayout(FlowLayout.LEFT, 12, 4));
        btnRow.add(exportExcelBtn);
        btnRow.add(exportPdfBtn);

        gbc.gridx = 0; gbc.gridy = row; gbc.gridwidth = 2;
        card.add(btnRow, gbc);

        wrapper.add(card, BorderLayout.NORTH);
        return wrapper;
    }

    // ==================== СПРАВОЧНИКИ И РЕДАКТОРЫ ====================
    private JTabbedPane createDictionariesTab() {
        JTabbedPane dictTabs = new JTabbedPane();
        dictTabs.addTab("Дисциплины (справочник)", createDisciplinesPanel());
        dictTabs.addTab("Преподаватели", createTeachersPanel());
        dictTabs.addTab("Группы и курсы", createGroupsPanel());
        dictTabs.addTab("Аудитории", createRoomsPanel());
        dictTabs.addTab("Учебная нагрузка и потоки", createSubjectsPanel());
        return dictTabs;
    }

    private JPanel createDisciplinesPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));

        DefaultTableModel model = new DefaultTableModel(new String[]{"ID", "Полное название дисциплины", "Сокращение", "Категория ауд. по умолчанию"}, 0) {
            @Override public boolean isCellEditable(int row, int column) { return false; }
        };
        JTable table = new JTable(model);
        table.setRowHeight(26);

        Runnable reload = () -> {
            model.setRowCount(0);
            for (Discipline d : context.getDisciplines()) {
                model.addRow(new Object[]{d.getId(), d.getName(), d.getShortName(), d.getDefaultRoomCategory()});
            }
        };
        reload.run();

        String[] categories = {"Любая", "Лекционный зал", "Компьютерный класс", "Химическая лаборатория", "Физическая лаборатория", "Стандартная", "Спортивный зал"};

        JButton addBtn = new JButton("+ Добавить дисциплину");
        addBtn.addActionListener(e -> {
            JTextField nameField = new JTextField();
            JTextField shortField = new JTextField();
            JComboBox<String> catBox = new JComboBox<>(categories);

            JPanel form = new JPanel(new GridLayout(3, 2, 6, 6));
            form.add(new JLabel("Название дисциплины:")); form.add(nameField);
            form.add(new JLabel("Краткое название:")); form.add(shortField);
            form.add(new JLabel("Категория ауд. по умолчанию:")); form.add(catBox);

            if (JOptionPane.showConfirmDialog(this, form, "Новая дисциплина в справочнике", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                    && !nameField.getText().isBlank()) {
                String name = nameField.getText().trim();
                String sh = shortField.getText().isBlank() ? name : shortField.getText().trim();
                context.getDisciplines().add(new Discipline("d" + System.currentTimeMillis(), name, sh, (String) catBox.getSelectedItem()));
                context.addLog("Справочник дисциплин", "Добавлена дисциплина: " + name);
                reload.run();
            }
        });

        JButton editBtn = new JButton("Изменить");
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row < 0) return;
            Discipline d = context.getDisciplines().get(row);

            JTextField nameField = new JTextField(d.getName());
            JTextField shortField = new JTextField(d.getShortName());
            JComboBox<String> catBox = new JComboBox<>(categories);
            catBox.setSelectedItem(d.getDefaultRoomCategory());

            JPanel form = new JPanel(new GridLayout(3, 2, 6, 6));
            form.add(new JLabel("Название дисциплины:")); form.add(nameField);
            form.add(new JLabel("Краткое название:")); form.add(shortField);
            form.add(new JLabel("Категория ауд. по умолчанию:")); form.add(catBox);

            if (JOptionPane.showConfirmDialog(this, form, "Редактирование дисциплины", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                    && !nameField.getText().isBlank()) {
                d.setName(nameField.getText().trim());
                d.setShortName(shortField.getText().isBlank() ? d.getName() : shortField.getText().trim());
                d.setDefaultRoomCategory((String) catBox.getSelectedItem());
                for (Subject s : context.getSubjects()) {
                    if (Objects.equals(s.getDisciplineId(), d.getId())) {
                        s.setName(d.getName());
                    }
                }
                context.addLog("Справочник дисциплин", "Изменена дисциплина: " + d.getName());
                reload.run();
                refreshGrid();
            }
        });

        JButton delBtn = new JButton("Удалить");
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                Discipline removed = context.getDisciplines().remove(row);
                context.addLog("Справочник дисциплин", "Удалена дисциплина: " + removed.getName());
                reload.run();
            }
        });

        JPanel btnPanel = new JPanel(new FlowLayout(FlowLayout.LEFT));
        btnPanel.add(addBtn);
        btnPanel.add(editBtn);
        btnPanel.add(delBtn);

        p.add(new JScrollPane(table), BorderLayout.CENTER);
        p.add(btnPanel, BorderLayout.SOUTH);
        return p;
    }

    private JPanel createTeachersPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));

        DefaultTableModel model = new DefaultTableModel(new String[]{"ID", "ФИО преподавателя", "Форточки", "Доступные дни/пары"}, 0) {
            @Override public boolean isCellEditable(int row, int column) { return false; }
        };
        JTable table = new JTable(model);
        table.setRowHeight(28);

        Runnable reload = () -> {
            model.setRowCount(0);
            for (Teacher t : context.getTeachers()) {
                String slotsStr = (t.getAvailableSlots() == null || t.getAvailableSlots().isEmpty())
                        ? "Любое время" : t.getAvailableSlots().toString();
                model.addRow(new Object[]{t.getId(), t.getFullName(), t.isAllowWindows() ? "Разрешены" : "Запрещены", slotsStr});
            }
        };
        reload.run();

        JButton addBtn = new JButton("+ Добавить преподавателя");
        addBtn.addActionListener(e -> {
            JTextField nameField = new JTextField();
            JCheckBox winBox = new JCheckBox("Разрешить форточки (окна между парами)", false);
            JTextField daysField = new JTextField("1,2,3,4,5");
            JTextField pairsField = new JTextField("1,2,3,4,5");

            JPanel form = new JPanel(new GridLayout(4, 2, 6, 6));
            form.add(new JLabel("ФИО преподавателя:")); form.add(nameField);
            form.add(new JLabel("Доступные дни (1=Пн..6=Сб):")); form.add(daysField);
            form.add(new JLabel("Доступные пары в эти дни:")); form.add(pairsField);
            form.add(new JLabel("Окна:")); form.add(winBox);

            if (JOptionPane.showConfirmDialog(this, form, "Новый преподаватель", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                    && !nameField.getText().isBlank()) {
                Map<Integer, List<Integer>> slots = parseTeacherSlots(daysField.getText(), pairsField.getText());
                String name = nameField.getText().trim();
                context.getTeachers().add(new Teacher("t" + System.currentTimeMillis(), name, winBox.isSelected(), slots));
                context.addLog("Преподаватели", "Добавлен преподаватель: " + name);
                reload.run();
                updateFilterBoxes();
            }
        });

        JButton editBtn = new JButton("Изменить");
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row < 0) return;
            Teacher t = context.getTeachers().get(row);

            String daysInit = "1,2,3,4,5";
            String pairsInit = "1,2,3,4,5";
            if (t.getAvailableSlots() != null && !t.getAvailableSlots().isEmpty()) {
                daysInit = String.join(",", t.getAvailableSlots().keySet().stream().map(String::valueOf).toList());
                List<Integer> firstPairs = t.getAvailableSlots().values().iterator().next();
                pairsInit = String.join(",", firstPairs.stream().map(String::valueOf).toList());
            }

            JTextField nameField = new JTextField(t.getFullName());
            JCheckBox winBox = new JCheckBox("Разрешить форточки", t.isAllowWindows());
            JTextField daysField = new JTextField(daysInit);
            JTextField pairsField = new JTextField(pairsInit);

            JPanel form = new JPanel(new GridLayout(4, 2, 6, 6));
            form.add(new JLabel("ФИО преподавателя:")); form.add(nameField);
            form.add(new JLabel("Доступные дни (1=Пн..6=Сб):")); form.add(daysField);
            form.add(new JLabel("Доступные пары в эти дни:")); form.add(pairsField);
            form.add(new JLabel("Окна:")); form.add(winBox);

            if (JOptionPane.showConfirmDialog(this, form, "Редактирование преподавателя", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                    && !nameField.getText().isBlank()) {
                t.setFullName(nameField.getText().trim());
                t.setAllowWindows(winBox.isSelected());
                t.setAvailableSlots(parseTeacherSlots(daysField.getText(), pairsField.getText()));
                context.addLog("Преподаватели", "Изменены данные преподавателя: " + t.getFullName());
                reload.run();
                updateFilterBoxes();
                refreshGrid();
            }
        });

        JButton delBtn = new JButton("Удалить");
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                Teacher removed = context.getTeachers().remove(row);
                context.addLog("Преподаватели", "Удалён преподаватель: " + removed.getFullName());
                reload.run();
                updateFilterBoxes();
            }
        });

        JPanel btnPanel = new JPanel(new FlowLayout(FlowLayout.LEFT));
        btnPanel.add(addBtn);
        btnPanel.add(editBtn);
        btnPanel.add(delBtn);

        p.add(new JScrollPane(table), BorderLayout.CENTER);
        p.add(btnPanel, BorderLayout.SOUTH);
        return p;
    }

    private Map<Integer, List<Integer>> parseTeacherSlots(String daysStr, String pairsStr) {
        Map<Integer, List<Integer>> slots = new HashMap<>();
        try {
            List<Integer> pairList = new ArrayList<>();
            for (String pStr : pairsStr.split(",")) {
                if (!pStr.trim().isEmpty()) pairList.add(Integer.parseInt(pStr.trim()));
            }
            for (String dStr : daysStr.split(",")) {
                if (!dStr.trim().isEmpty()) slots.put(Integer.parseInt(dStr.trim()), new ArrayList<>(pairList));
            }
        } catch (Exception ignored) {}
        return slots;
    }

    private JPanel createGroupsPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));

        DefaultTableModel model = new DefaultTableModel(new String[]{"ID", "Факультет", "Курс", "Специальность", "Группа", "Студентов", "Подгруппы", "Форточки"}, 0) {
            @Override public boolean isCellEditable(int row, int column) { return false; }
        };
        JTable table = new JTable(model);
        table.setRowHeight(26);

        Runnable reload = () -> {
            model.setRowCount(0);
            for (StudentGroup g : context.getGroups()) {
                String sgText = g.getSubgroups().isEmpty() ? "Нет" : g.getSubgroups().size() + " шт. (" +
                        String.join(", ", g.getSubgroups().stream().map(Subgroup::getName).toList()) + ")";
                model.addRow(new Object[]{g.getId(), g.getFaculty(), g.getCourse() + " курс", g.getSpecialty(),
                        g.getName(), g.getTotalStudents(), sgText, g.isAllowWindows() ? "Да" : "Нет"});
            }
        };
        reload.run();

        JButton addBtn = new JButton("+ Добавить группу");
        addBtn.addActionListener(e -> {
            JComboBox<String> facBox = new JComboBox<>(BRGTU_FACULTIES.toArray(new String[0]));
            facBox.setEditable(true);
            JComboBox<Integer> courseBox = new JComboBox<>(new Integer[]{1, 2, 3, 4, 5});
            JTextField specField = new JTextField("Программное обеспечение информационных технологий");
            JTextField nameField = new JTextField("ПО-20/26");
            JTextField countField = new JTextField("28");
            JCheckBox splitSubgroups = new JCheckBox("Разделить на Подгруппу А и Подгруппу Б", true);
            JCheckBox winBox = new JCheckBox("Разрешить форточки у группы", false);

            JPanel form = new JPanel(new GridLayout(7, 2, 6, 6));
            form.add(new JLabel("Факультет:")); form.add(facBox);
            form.add(new JLabel("Курс:")); form.add(courseBox);
            form.add(new JLabel("Специальность:")); form.add(specField);
            form.add(new JLabel("Название группы:")); form.add(nameField);
            form.add(new JLabel("Всего студентов:")); form.add(countField);
            form.add(new JLabel("Деление:")); form.add(splitSubgroups);
            form.add(new JLabel("Окна:")); form.add(winBox);

            if (JOptionPane.showConfirmDialog(this, form, "Новая группа", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                    && !nameField.getText().isBlank()) {
                int total = Integer.parseInt(countField.getText().trim());
                List<Subgroup> subs = new ArrayList<>();
                if (splitSubgroups.isSelected()) {
                    int half = total / 2;
                    subs.add(new Subgroup("sgA_" + System.currentTimeMillis(), "Подгруппа А", half));
                    subs.add(new Subgroup("sgB_" + System.currentTimeMillis(), "Подгруппа Б", total - half));
                }
                String gName = nameField.getText().trim();
                context.getGroups().add(new StudentGroup("g" + System.currentTimeMillis(), gName,
                        facBox.getSelectedItem().toString().trim(), (Integer) courseBox.getSelectedItem(),
                        specField.getText().trim(), total, winBox.isSelected(), subs));
                context.addLog("Группы", "Добавлена группа: " + gName);
                reload.run();
                rebuildFacultiesScreen();
                updateFilterBoxes();
            }
        });

        JButton editBtn = new JButton("Изменить");
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row < 0) return;
            StudentGroup g = context.getGroups().get(row);

            JComboBox<String> facBox = new JComboBox<>(BRGTU_FACULTIES.toArray(new String[0]));
            facBox.setEditable(true);
            facBox.setSelectedItem(g.getFaculty());
            JComboBox<Integer> courseBox = new JComboBox<>(new Integer[]{1, 2, 3, 4, 5});
            courseBox.setSelectedItem(g.getCourse());
            JTextField specField = new JTextField(g.getSpecialty());
            JTextField nameField = new JTextField(g.getName());
            JTextField countField = new JTextField(String.valueOf(g.getTotalStudents()));
            JCheckBox winBox = new JCheckBox("Разрешить форточки у группы", g.isAllowWindows());

            JPanel form = new JPanel(new GridLayout(6, 2, 6, 6));
            form.add(new JLabel("Факультет:")); form.add(facBox);
            form.add(new JLabel("Курс:")); form.add(courseBox);
            form.add(new JLabel("Специальность:")); form.add(specField);
            form.add(new JLabel("Название группы:")); form.add(nameField);
            form.add(new JLabel("Всего студентов:")); form.add(countField);
            form.add(new JLabel("Окна:")); form.add(winBox);

            if (JOptionPane.showConfirmDialog(this, form, "Редактирование группы", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                    && !nameField.getText().isBlank()) {
                g.setFaculty(facBox.getSelectedItem().toString().trim());
                g.setCourse((Integer) courseBox.getSelectedItem());
                g.setSpecialty(specField.getText().trim());
                g.setName(nameField.getText().trim());
                g.setTotalStudents(Integer.parseInt(countField.getText().trim()));
                g.setAllowWindows(winBox.isSelected());
                context.addLog("Группы", "Изменена группа: " + g.getName());
                reload.run();
                rebuildFacultiesScreen();
                updateFilterBoxes();
                refreshGrid();
            }
        });

        // Кнопка перевода групп на следующий курс (п. 8)
        JButton promoteBtn = new JButton("Перевести все группы на +1 курс");
        promoteBtn.setBackground(accentColor);
        promoteBtn.setForeground(Color.WHITE);
        promoteBtn.addActionListener(e -> {
            if (context.getGroups().isEmpty()) return;

            String[] opts = {"Перевести (+1 курс, выпускников 5+ удалить)", "Перевести (+1 курс без удаления)", "Отмена"};
            int ans = JOptionPane.showOptionDialog(this,
                    "Перевод учебного года: увеличить номер курса у всех групп?",
                    "Перевод на следующий курс", JOptionPane.DEFAULT_OPTION, JOptionPane.QUESTION_MESSAGE, null, opts, opts[0]);

            if (ans == 0 || ans == 1) {
                List<StudentGroup> graduated = new ArrayList<>();
                for (StudentGroup g : context.getGroups()) {
                    g.setCourse(g.getCourse() + 1);
                    // Автообновление цифры курса в названии группы (например ПО-11 -> ПО-21)
                    g.setName(g.getName().replaceFirst("-(\\d)", "-" + g.getCourse()));
                    if (ans == 0 && g.getCourse() > 5) {
                        graduated.add(g);
                    }
                }

                if (!graduated.isEmpty()) {
                    Set<String> gradIds = new HashSet<>();
                    for (StudentGroup g : graduated) gradIds.add(g.getId());
                    Set<String> subjIds = new HashSet<>();
                    for (Subject s : context.getSubjects()) {
                        if (gradIds.contains(s.getGroupId())) subjIds.add(s.getId());
                    }
                    context.getLessons().removeIf(l -> subjIds.contains(l.getSubjectId()));
                    context.getSubjects().removeIf(s -> gradIds.contains(s.getGroupId()));
                    context.getGroups().removeAll(graduated);
                }

                context.addLog("Учебный год", "Выполнен перевод групп на +1 курс (выпущено групп: " + graduated.size() + ")");
                reload.run();
                rebuildFacultiesScreen();
                updateFilterBoxes();
                refreshGrid();
            }
        });

        JButton delBtn = new JButton("Удалить");
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                StudentGroup removed = context.getGroups().remove(row);
                List<String> subjIdsToRemove = context.getSubjects().stream()
                        .filter(s -> Objects.equals(s.getGroupId(), removed.getId()))
                        .map(Subject::getId).toList();
                context.getLessons().removeIf(l -> subjIdsToRemove.contains(l.getSubjectId()));
                context.getSubjects().removeIf(s -> Objects.equals(s.getGroupId(), removed.getId()));
                context.addLog("Группы", "Удалена группа: " + removed.getName());
                reload.run();
                rebuildFacultiesScreen();
                updateFilterBoxes();
                refreshGrid();
            }
        });

        JPanel btnPanel = new JPanel(new FlowLayout(FlowLayout.LEFT));
        btnPanel.add(addBtn);
        btnPanel.add(editBtn);
        btnPanel.add(promoteBtn);
        btnPanel.add(delBtn);

        p.add(new JScrollPane(table), BorderLayout.CENTER);
        p.add(btnPanel, BorderLayout.SOUTH);
        return p;
    }

    private JPanel createRoomsPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));

        DefaultTableModel model = new DefaultTableModel(new String[]{"ID", "Номер", "Категория аудитории", "Вместимость", "Разрешённые типы пар"}, 0) {
            @Override public boolean isCellEditable(int row, int column) { return false; }
        };
        JTable table = new JTable(model);
        table.setRowHeight(26);

        Runnable reload = () -> {
            model.setRowCount(0);
            for (Room r : settings.getRooms()) {
                model.addRow(new Object[]{r.getId(), r.getNumber(), r.getCategory(), r.getCapacity(), r.getAllowedTypes()});
            }
        };
        reload.run();

        String[] categories = {"Лекционный зал", "Компьютерный класс", "Химическая лаборатория", "Физическая лаборатория", "Стандартная", "Спортивный зал"};

        JButton addBtn = new JButton("+ Добавить аудиторию");
        addBtn.addActionListener(e -> {
            JTextField numField = new JTextField();
            JComboBox<String> catBox = new JComboBox<>(categories);
            JTextField capField = new JTextField("30");
            JCheckBox lecCheck = new JCheckBox("Лекции (LECTURE)", true);
            JCheckBox pracCheck = new JCheckBox("Практики (PRACTICE)", true);
            JCheckBox labCheck = new JCheckBox("Лабораторные (LAB)", false);

            JPanel form = new JPanel(new GridLayout(6, 2, 6, 6));
            form.add(new JLabel("Номер аудитории:")); form.add(numField);
            form.add(new JLabel("Категория аудитории:")); form.add(catBox);
            form.add(new JLabel("Вместимость (мест):")); form.add(capField);
            form.add(new JLabel("Типы:")); form.add(lecCheck);
            form.add(new JLabel("")); form.add(pracCheck);
            form.add(new JLabel("")); form.add(labCheck);

            if (JOptionPane.showConfirmDialog(this, form, "Новая аудитория", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                    && !numField.getText().isBlank()) {
                List<LessonType> types = new ArrayList<>();
                if (lecCheck.isSelected()) types.add(LessonType.LECTURE);
                if (pracCheck.isSelected()) types.add(LessonType.PRACTICE);
                if (labCheck.isSelected()) types.add(LessonType.LAB);
                if (types.isEmpty()) types.add(LessonType.PRACTICE);
                String num = numField.getText().trim();
                settings.getRooms().add(new Room("r" + System.currentTimeMillis(), num,
                        (String) catBox.getSelectedItem(), Integer.parseInt(capField.getText().trim()), types));
                context.addLog("Аудитории", "Добавлена аудитория: " + num);
                reload.run();
            }
        });

        JButton editBtn = new JButton("Изменить");
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row < 0) return;
            Room r = settings.getRooms().get(row);

            JTextField numField = new JTextField(r.getNumber());
            JComboBox<String> catBox = new JComboBox<>(categories);
            catBox.setSelectedItem(r.getCategory());
            JTextField capField = new JTextField(String.valueOf(r.getCapacity()));
            JCheckBox lecCheck = new JCheckBox("Лекции (LECTURE)", r.getAllowedTypes().contains(LessonType.LECTURE));
            JCheckBox pracCheck = new JCheckBox("Практики (PRACTICE)", r.getAllowedTypes().contains(LessonType.PRACTICE));
            JCheckBox labCheck = new JCheckBox("Лабораторные (LAB)", r.getAllowedTypes().contains(LessonType.LAB));

            JPanel form = new JPanel(new GridLayout(6, 2, 6, 6));
            form.add(new JLabel("Номер аудитории:")); form.add(numField);
            form.add(new JLabel("Категория аудитории:")); form.add(catBox);
            form.add(new JLabel("Вместимость (мест):")); form.add(capField);
            form.add(new JLabel("Типы:")); form.add(lecCheck);
            form.add(new JLabel("")); form.add(pracCheck);
            form.add(new JLabel("")); form.add(labCheck);

            if (JOptionPane.showConfirmDialog(this, form, "Редактирование аудитории", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                    && !numField.getText().isBlank()) {
                List<LessonType> types = new ArrayList<>();
                if (lecCheck.isSelected()) types.add(LessonType.LECTURE);
                if (pracCheck.isSelected()) types.add(LessonType.PRACTICE);
                if (labCheck.isSelected()) types.add(LessonType.LAB);
                if (types.isEmpty()) types.add(LessonType.PRACTICE);

                r.setNumber(numField.getText().trim());
                r.setCategory((String) catBox.getSelectedItem());
                r.setCapacity(Integer.parseInt(capField.getText().trim()));
                r.setAllowedTypes(types);
                context.addLog("Аудитории", "Изменена аудитория: " + r.getNumber());
                reload.run();
                refreshGrid();
            }
        });

        JButton delBtn = new JButton("Удалить");
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                Room removed = settings.getRooms().remove(row);
                context.addLog("Аудитории", "Удалена аудитория: " + removed.getNumber());
                reload.run();
            }
        });

        JPanel btnPanel = new JPanel(new FlowLayout(FlowLayout.LEFT));
        btnPanel.add(addBtn);
        btnPanel.add(editBtn);
        btnPanel.add(delBtn);

        p.add(new JScrollPane(table), BorderLayout.CENTER);
        p.add(btnPanel, BorderLayout.SOUTH);
        return p;
    }

    private JPanel createSubjectsPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));

        DefaultTableModel model = new DefaultTableModel(
                new String[]{"ID", "Дисциплина", "Тип", "Поток", "Неделя", "Категория ауд.", "Пар", "Семестр", "Группа / Подгруппа", "Преподаватель"}, 0) {
            @Override public boolean isCellEditable(int row, int column) { return false; }
        };
        JTable table = new JTable(model);
        table.setRowHeight(26);

        Runnable reload = () -> {
            model.setRowCount(0);
            for (Subject s : context.getSubjects()) {
                StudentGroup g = findGroup(s.getGroupId());
                Teacher t = findTeacher(s.getTeacherId());
                String grpStr = g != null ? g.getName() + " (" + g.getCourse() + " к.)" : "?";
                if (g != null && s.getSubgroupId() != null) {
                    String sg = g.getSubgroups().stream().filter(sub -> sub.getId().equals(s.getSubgroupId())).map(Subgroup::getName).findFirst().orElse("");
                    if (!sg.isEmpty()) grpStr += " [" + sg + "]";
                }
                String weekStr = s.getPreferredWeekType() == WeekType.UPPER ? "Верхняя"
                        : (s.getPreferredWeekType() == WeekType.LOWER ? "Нижняя" : "Каждая");
                String streamStr = (s.getStreamId() != null && !s.getStreamId().isBlank()) ? s.getStreamId() : "—";
                model.addRow(new Object[]{s.getId(), s.getName(), s.getType(), streamStr, weekStr, s.getRequiredRoomCategory(),
                        s.getTotalLessons(), s.getStartWeek() + "–" + s.getEndWeek(), grpStr, t != null ? t.getFullName() : "?"});
            }
        };
        reload.run();

        JButton addBtn = new JButton("+ Добавить нагрузку");
        addBtn.addActionListener(e -> openSubjectEditorDialog(null, reload));

        JButton editBtn = new JButton("Изменить");
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                openSubjectEditorDialog(context.getSubjects().get(row), reload);
            }
        });

        JButton delBtn = new JButton("Удалить");
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                Subject removed = context.getSubjects().remove(row);
                context.getLessons().removeIf(l -> Objects.equals(l.getSubjectId(), removed.getId()));
                context.addLog("Учебная нагрузка", "Удалена нагрузка: " + removed.getName());
                reload.run();
                refreshGrid();
            }
        });

        JPanel btnPanel = new JPanel(new FlowLayout(FlowLayout.LEFT));
        btnPanel.add(addBtn);
        btnPanel.add(editBtn);
        btnPanel.add(delBtn);

        p.add(new JScrollPane(table), BorderLayout.CENTER);
        p.add(btnPanel, BorderLayout.SOUTH);
        return p;
    }

       private void openSubjectEditorDialog(Subject existing, Runnable reload) {
        if (context.getGroups().isEmpty()) {
            JOptionPane.showMessageDialog(this, "Сначала добавьте хотя бы одну группу!");
            return;
        }

        // 1. Дисциплина (выбор из справочника или ввод новой)
        List<Discipline> discList = new ArrayList<>(context.getDisciplines());
        JComboBox<String> discBox = new JComboBox<>();
        discBox.setEditable(true);
        for (Discipline d : discList) {
            discBox.addItem(d.getName());
        }
        if (existing != null) {
            discBox.setSelectedItem(existing.getName());
        }

        JComboBox<LessonType> typeBox = new JComboBox<>(LessonType.values());
        if (existing != null) typeBox.setSelectedItem(existing.getType());

        // 2. Поток (выбор из уже существующих потоков или ввод нового кода)
        JComboBox<String> streamBox = new JComboBox<>();
        streamBox.setEditable(true);
        streamBox.addItem("");
        Set<String> existingStreams = new LinkedHashSet<>();
        for (Subject s : context.getSubjects()) {
            if (s.getStreamId() != null && !s.getStreamId().isBlank()) {
                existingStreams.add(s.getStreamId());
            }
        }
        for (String st : existingStreams) streamBox.addItem(st);
        streamBox.setSelectedItem(existing != null && existing.getStreamId() != null ? existing.getStreamId() : "");
        streamBox.setToolTipText("Выберите существующий поток или введите новый код (например, ПОТОК-1) для совместной лекции нескольких групп");

        String[] weekOptions = {
                "BOTH: Каждую неделю (целая ячейка)",
                "UPPER: Верхняя неделя (делит ячейку)",
                "LOWER: Нижняя неделя (делит ячейку)"
        };
        JComboBox<String> weekPrefBox = new JComboBox<>(weekOptions);
        if (existing != null) {
            if (existing.getPreferredWeekType() == WeekType.UPPER) weekPrefBox.setSelectedIndex(1);
            else if (existing.getPreferredWeekType() == WeekType.LOWER) weekPrefBox.setSelectedIndex(2);
        }

        String[] categories = {"Любая", "Лекционный зал", "Компьютерный класс", "Химическая лаборатория", "Физическая лаборатория", "Стандартная", "Спортивный зал"};
        JComboBox<String> reqCatBox = new JComboBox<>(categories);
        if (existing != null) reqCatBox.setSelectedItem(existing.getRequiredRoomCategory());

        discBox.addActionListener(ev -> {
            Object sel = discBox.getSelectedItem();
            if (sel != null) {
                for (Discipline d : discList) {
                    if (d.getName().equalsIgnoreCase(sel.toString().trim())) {
                        reqCatBox.setSelectedItem(d.getDefaultRoomCategory());
                        break;
                    }
                }
            }
        });

        JTextField lessonsCountField = new JTextField(existing != null ? String.valueOf(existing.getTotalLessons()) : "16");
        JTextField startWeekField = new JTextField(existing != null ? String.valueOf(existing.getStartWeek()) : "1");
        JTextField endWeekField = new JTextField(existing != null ? String.valueOf(existing.getEndWeek()) : "16");

        // 3. Преподаватель с живым поиском и возможностью ввести нового
        List<Teacher> teachersList = new ArrayList<>(context.getTeachers());
        JComboBox<String> teacherBox = new JComboBox<>();
        teacherBox.setEditable(true);
        for (Teacher t : teachersList) {
            teacherBox.addItem(t.getFullName());
        }
        if (existing != null) {
            Teacher et = findTeacher(existing.getTeacherId());
            if (et != null) teacherBox.setSelectedItem(et.getFullName());
        } else {
            teacherBox.setSelectedItem("");
        }

        // Живой поиск по мере ввода текста в поле преподавателя
        JTextField teacherEditor = (JTextField) teacherBox.getEditor().getEditorComponent();
        teacherEditor.putClientProperty("JTextField.placeholderText", "Начните вводить ФИО для поиска или введите нового...");
        teacherEditor.addKeyListener(new java.awt.event.KeyAdapter() {
            @Override
            public void keyReleased(java.awt.event.KeyEvent e) {
                int code = e.getKeyCode();
                if (code == java.awt.event.KeyEvent.VK_UP || code == java.awt.event.KeyEvent.VK_DOWN
                        || code == java.awt.event.KeyEvent.VK_ENTER || code == java.awt.event.KeyEvent.VK_ESCAPE) {
                    return;
                }
                String query = teacherEditor.getText();
                String lower = query.toLowerCase().trim();
                DefaultComboBoxModel<String> filteredModel = new DefaultComboBoxModel<>();
                for (Teacher t : teachersList) {
                    if (lower.isEmpty() || t.getFullName().toLowerCase().contains(lower)) {
                        filteredModel.addElement(t.getFullName());
                    }
                }
                teacherBox.setModel(filteredModel);
                teacherEditor.setText(query);
                if (filteredModel.getSize() > 0 && !lower.isEmpty()) {
                    teacherBox.showPopup();
                } else {
                    teacherBox.hidePopup();
                }
            }
        });

        Set<String> facSet = new LinkedHashSet<>();
        for (StudentGroup g : context.getGroups()) {
            if (g.getFaculty() != null && !g.getFaculty().isBlank()) facSet.add(g.getFaculty());
        }
        JComboBox<String> facBox = new JComboBox<>(facSet.toArray(new String[0]));
        JComboBox<Integer> courseBox = new JComboBox<>();
        JComboBox<String> groupBox = new JComboBox<>();
        JComboBox<String> subgroupBox = new JComboBox<>();

        List<StudentGroup> filteredGroups = new ArrayList<>();
        List<Subgroup> filteredSubgroups = new ArrayList<>();

        Runnable updateSubgroups = () -> {
            subgroupBox.removeAllItems();
            filteredSubgroups.clear();
            subgroupBox.addItem("Вся группа целиком");
            int gIdx = groupBox.getSelectedIndex();
            if (gIdx >= 0 && gIdx < filteredGroups.size()) {
                StudentGroup g = filteredGroups.get(gIdx);
                for (Subgroup sg : g.getSubgroups()) {
                    filteredSubgroups.add(sg);
                    subgroupBox.addItem(sg.getName() + " (" + sg.getStudentCount() + " чел.)");
                }
            }
            if (existing != null && existing.getSubgroupId() != null) {
                for (int i = 0; i < filteredSubgroups.size(); i++) {
                    if (Objects.equals(filteredSubgroups.get(i).getId(), existing.getSubgroupId())) {
                        subgroupBox.setSelectedIndex(i + 1);
                        return;
                    }
                }
            }
            if (typeBox.getSelectedItem() == LessonType.LAB && subgroupBox.getItemCount() > 1) {
                subgroupBox.setSelectedIndex(1);
            } else {
                subgroupBox.setSelectedIndex(0);
            }
        };

        Runnable updateGroups = () -> {
            groupBox.removeAllItems();
            filteredGroups.clear();
            String selFac = (String) facBox.getSelectedItem();
            Integer selCourse = (Integer) courseBox.getSelectedItem();
            if (selFac != null && selCourse != null) {
                for (StudentGroup g : context.getGroups()) {
                    if (Objects.equals(g.getFaculty(), selFac) && g.getCourse() == selCourse) {
                        filteredGroups.add(g);
                        groupBox.addItem(g.getName() + " (" + g.getTotalStudents() + " студ.)");
                    }
                }
            }
            if (existing != null) {
                for (int i = 0; i < filteredGroups.size(); i++) {
                    if (Objects.equals(filteredGroups.get(i).getId(), existing.getGroupId())) {
                        groupBox.setSelectedIndex(i);
                        break;
                    }
                }
            }
            updateSubgroups.run();
        };

        Runnable updateCourses = () -> {
            courseBox.removeAllItems();
            String selFac = (String) facBox.getSelectedItem();
            if (selFac != null) {
                Set<Integer> courses = new TreeSet<>();
                for (StudentGroup g : context.getGroups()) {
                    if (Objects.equals(g.getFaculty(), selFac)) courses.add(g.getCourse());
                }
                for (Integer c : courses) courseBox.addItem(c);
            }
            if (existing != null) {
                StudentGroup eg = findGroup(existing.getGroupId());
                if (eg != null) courseBox.setSelectedItem(eg.getCourse());
            }
            updateGroups.run();
        };

        facBox.addActionListener(ev -> updateCourses.run());
        courseBox.addActionListener(ev -> updateGroups.run());
        groupBox.addActionListener(ev -> updateSubgroups.run());
        typeBox.addActionListener(ev -> updateSubgroups.run());

        if (existing != null) {
            StudentGroup eg = findGroup(existing.getGroupId());
            if (eg != null) facBox.setSelectedItem(eg.getFaculty());
        }
        updateCourses.run();

        JPanel form = new JPanel(new GridLayout(13, 2, 6, 6));
        form.add(new JLabel("Преподаватель (поиск или ввод):")); form.add(teacherBox);
        form.add(new JLabel("Дисциплина (из справочника):")); form.add(discBox);
        form.add(new JLabel("Тип занятия:")); form.add(typeBox);
        form.add(new JLabel("Код потока (для совместных лекций):")); form.add(streamBox);
        form.add(new JLabel("Неделя проведения:")); form.add(weekPrefBox);
        form.add(new JLabel("Требуемая категория ауд.:")); form.add(reqCatBox);
        form.add(new JLabel("Всего пар за семестр:")); form.add(lessonsCountField);
        form.add(new JLabel("Начальная неделя (1..16):")); form.add(startWeekField);
        form.add(new JLabel("Конечная неделя (1..16):")); form.add(endWeekField);
        form.add(new JLabel("1. Факультет:")); form.add(facBox);
        form.add(new JLabel("2. Курс:")); form.add(courseBox);
        form.add(new JLabel("3. Группа:")); form.add(groupBox);
        form.add(new JLabel("4. Подгруппа:")); form.add(subgroupBox);

        String dlgTitle = existing == null ? "Новая учебная нагрузка" : "Редактирование нагрузки";
        if (JOptionPane.showConfirmDialog(this, form, dlgTitle, JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION) {
            String teacherName = teacherEditor.getText().trim();
            String subjName = discBox.getSelectedItem() != null ? discBox.getSelectedItem().toString().trim() : "";
            int gIdx = groupBox.getSelectedIndex();
            if (teacherName.isBlank() || subjName.isBlank() || gIdx < 0) {
                JOptionPane.showMessageDialog(this, "Заполните преподавателя, дисциплину и группу!");
                return;
            }

            // Поиск преподавателя или автоматическое создание нового
            String tId = null;
            for (Teacher t : context.getTeachers()) {
                if (t.getFullName().equalsIgnoreCase(teacherName)) {
                    tId = t.getId();
                    break;
                }
            }
            if (tId == null) {
                tId = "t" + System.currentTimeMillis();
                context.getTeachers().add(new Teacher(tId, teacherName, false, new HashMap<>()));
                context.addLog("Преподаватели", "Автоматически добавлен преподаватель: " + teacherName);
                updateFilterBoxes();
            }

            // Поиск дисциплины или автоматическое создание новой
            String discId = null;
            for (Discipline d : discList) {
                if (d.getName().equalsIgnoreCase(subjName)) {
                    discId = d.getId();
                    break;
                }
            }
            if (discId == null) {
                discId = "d" + System.currentTimeMillis();
                context.getDisciplines().add(new Discipline(discId, subjName, subjName, (String) reqCatBox.getSelectedItem()));
            }

            String gId = filteredGroups.get(gIdx).getId();
            int sgIdx = subgroupBox.getSelectedIndex();
            String sgId = (sgIdx > 0 && sgIdx - 1 < filteredSubgroups.size())
                    ? filteredSubgroups.get(sgIdx - 1).getId() : null;

            WeekType prefWt = WeekType.valueOf(weekPrefBox.getSelectedItem().toString().split(":")[0]);
            String streamCode = streamBox.getSelectedItem() != null ? streamBox.getSelectedItem().toString().trim() : "";

            if (existing == null) {
                context.getSubjects().add(new Subject(
                        "s" + System.currentTimeMillis(),
                        discId,
                        subjName,
                        (LessonType) typeBox.getSelectedItem(),
                        (String) reqCatBox.getSelectedItem(),
                        prefWt,
                        Integer.parseInt(lessonsCountField.getText().trim()),
                        Integer.parseInt(startWeekField.getText().trim()),
                        Integer.parseInt(endWeekField.getText().trim()),
                        tId, gId, sgId, streamCode
                ));
                context.addLog("Учебная нагрузка", "Добавлена нагрузка: " + subjName + " (" + teacherName + ")"
                        + (streamCode.isEmpty() ? "" : " [поток " + streamCode + "]"));
            } else {
                existing.setDisciplineId(discId);
                existing.setName(subjName);
                existing.setType((LessonType) typeBox.getSelectedItem());
                existing.setRequiredRoomCategory((String) reqCatBox.getSelectedItem());
                existing.setPreferredWeekType(prefWt);
                existing.setTotalLessons(Integer.parseInt(lessonsCountField.getText().trim()));
                existing.setStartWeek(Integer.parseInt(startWeekField.getText().trim()));
                existing.setEndWeek(Integer.parseInt(endWeekField.getText().trim()));
                existing.setTeacherId(tId);
                existing.setGroupId(gId);
                existing.setSubgroupId(sgId);
                existing.setStreamId(streamCode);
                context.addLog("Учебная нагрузка", "Изменена нагрузка: " + subjName);
            }

            reload.run();
            refreshGrid();
        }
    }
    // ==================== ВКЛАДКА ЖУРНАЛА ДЕЙСТВИЙ (ЛОГИ) ====================
    private JPanel createLogsTab() {
        JPanel p = new JPanel(new BorderLayout(8, 8));
        p.setBorder(new EmptyBorder(12, 14, 12, 14));

        DefaultTableModel model = new DefaultTableModel(new String[]{"Дата и время", "Раздел", "Описание действия"}, 0) {
            @Override public boolean isCellEditable(int row, int column) { return false; }
        };
        JTable table = new JTable(model);
        table.setRowHeight(25);
        table.getColumnModel().getColumn(0).setPreferredWidth(150);
        table.getColumnModel().getColumn(1).setPreferredWidth(180);
        table.getColumnModel().getColumn(2).setPreferredWidth(750);

        Runnable reloadLogs = () -> {
            model.setRowCount(0);
            if (context.getLogs() != null) {
                for (AuditLogEntry entry : context.getLogs()) {
                    model.addRow(new Object[]{entry.getTimestamp(), entry.getCategory(), entry.getAction()});
                }
            }
        };
        reloadLogs.run();
        refreshLogsAction = reloadLogs;

        JButton refreshBtn = new JButton("Обновить журнал");
        refreshBtn.addActionListener(e -> reloadLogs.run());

        JButton clearLogsBtn = new JButton("Очистить логи");
        clearLogsBtn.addActionListener(e -> {
            if (context.getLogs() != null) context.getLogs().clear();
            context.addLog("Система", "Журнал действий очищен пользователем");
            reloadLogs.run();
        });

        JPanel top = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 4));
        top.add(refreshBtn);
        top.add(clearLogsBtn);

        p.add(top, BorderLayout.NORTH);
        p.add(new JScrollPane(table), BorderLayout.CENTER);
        return p;
    }

    // ==================== НАСТРОЙКИ ====================
    private JPanel createSettingsTab() {
        JPanel wrapper = new JPanel(new BorderLayout());
        JPanel form = new JPanel(new GridBagLayout());
        form.setBorder(new EmptyBorder(20, 24, 20, 24));

        GridBagConstraints gbc = new GridBagConstraints();
        gbc.insets = new Insets(10, 10, 10, 10);
        gbc.anchor = GridBagConstraints.WEST;
        gbc.fill = GridBagConstraints.HORIZONTAL;

        String[] densities = {"Компактная (как печатный лист)", "Стандартная", "Просторная (воздушная)"};
        JComboBox<String> densityCombo = new JComboBox<>(densities);
        densityCombo.setSelectedIndex(1);
        densityCombo.addActionListener(e -> {
            int idx = densityCombo.getSelectedIndex();
            gridGap = (idx == 0) ? 1 : (idx == 1 ? 4 : 10);
            refreshGrid();
        });

        JCheckBox roundCheck = new JCheckBox("Скруглённые кнопки и поля", true);
        roundCheck.addActionListener(e -> {
            int arc = roundCheck.isSelected() ? 14 : 2;
            UIManager.put("Button.arc", arc);
            UIManager.put("Component.arc", arc);
            SwingUtilities.updateComponentTreeUI(this);
        });

        JTextField univField = new JTextField(universityTitle, 32);
        JButton applyTitleBtn = new JButton("Применить заголовок");
        applyTitleBtn.addActionListener(e -> {
            if (!univField.getText().isBlank()) {
                universityTitle = univField.getText().trim();
                universityBanner.setText(universityTitle);
                context.addLog("Настройки", "Изменён заголовок университета: " + universityTitle);
            }
        });

        JCheckBox satCheck = new JCheckBox("Разрешить занятия в субботу (6-й учебный день)", settings.isSaturdayEnabled());
        satCheck.addActionListener(e -> {
            settings.setSaturdayEnabled(satCheck.isSelected());
            context.addLog("Настройки", "Суббота " + (satCheck.isSelected() ? "включена" : "отключена"));
            refreshGrid();
        });

        int r = 0;
        addFormRow(form, gbc, r++, "Плотность ячеек сетки:", densityCombo);

        JPanel titlePanel = new JPanel(new FlowLayout(FlowLayout.LEFT, 4, 0));
        titlePanel.add(univField);
        titlePanel.add(applyTitleBtn);
        addFormRow(form, gbc, r++, "Заголовок университета в шапке:", titlePanel);

        gbc.gridx = 0; gbc.gridy = r++; gbc.gridwidth = 2;
        form.add(roundCheck, gbc);

        gbc.gridy = r++;
        form.add(satCheck, gbc);

        wrapper.add(form, BorderLayout.NORTH);
        return wrapper;
    }

    private void addFormRow(JPanel panel, GridBagConstraints gbc, int row, String labelText, Component comp) {
        gbc.gridwidth = 1;
        gbc.gridx = 0;
        gbc.gridy = row;
        JLabel lbl = new JLabel(labelText);
        lbl.setFont(new Font("Segoe UI", Font.BOLD, currentFontSize));
        panel.add(lbl, gbc);

        gbc.gridx = 1;
        panel.add(comp, gbc);
    }

    private void changeZoom(double delta) {
        zoomFactor = Math.max(0.65, Math.min(1.6, zoomFactor + delta));
        if (zoomLabel != null) zoomLabel.setText(Math.round(zoomFactor * 100) + "%");
        refreshGrid();
    }

    private void openFileAutomatically(File file) {
        try {
            if (Desktop.isDesktopSupported() && file.exists()) Desktop.getDesktop().open(file);
            else JOptionPane.showMessageDialog(this, "Файл сохранён: " + file.getAbsolutePath());
        } catch (Exception e) {
            JOptionPane.showMessageDialog(this, "Файл сохранён: " + file.getPath());
        }
    }

    private Subject findSubject(String id) {
        return context.getSubjects().stream().filter(s -> s.getId().equals(id)).findFirst().orElse(null);
    }

    private Room findRoom(String id) {
        return settings.getRooms().stream().filter(r -> r.getId().equals(id)).findFirst().orElse(null);
    }

    private StudentGroup findGroup(String id) {
        return context.getGroups().stream().filter(g -> g.getId().equals(id)).findFirst().orElse(null);
    }

    private Teacher findTeacher(String id) {
        return context.getTeachers().stream().filter(t -> t.getId().equals(id)).findFirst().orElse(null);
    }

    private Discipline findDiscipline(String id) {
        return context.getDisciplines().stream().filter(d -> d.getId().equals(id)).findFirst().orElse(null);
    }
}