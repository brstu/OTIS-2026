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
import java.util.logging.Level;
import java.util.logging.Logger;

public class MainWindow extends JFrame {
    private static final Logger LOGGER = Logger.getLogger(MainWindow.class.getName());

    private static final String FONT_NAME = "Segoe UI";
    private static final String LOG_SYSTEM = "Система";
    private static final String LOG_GRID = "Сетка";
    private static final String LOG_SETTINGS = "Настройки";
    private static final String LOG_TEACHERS = "Преподаватели";
    private static final String LOG_GROUPS = "Группы";
    private static final String LOG_ROOMS = "Аудитории";
    private static final String LOG_DISCIPLINES = "Справочник дисциплин";
    private static final String LOG_LOAD = "Учебная нагрузка";

    private static final String CARD_FACULTIES = "FACULTIES";
    private static final String CARD_COURSES = "COURSES";
    private static final String CARD_SPECIALTIES = "SPECIALTIES";
    private static final String CARD_GRID = "GRID";

    private static final String HTML_OPEN = "<html>";
    private static final String HTML_BOLD_OPEN = "<html><b>";
    private static final String HTML_CLOSE = "</html>";

    private static final String ALL_GROUPS_TEXT = "Все группы раздела";
    private static final String ALL_TEACHERS_TEXT = "Все преподаватели";
    private static final String SLOT_PAIR_SEP = ", пара ";

    private static final String BTN_EDIT = "Изменить";
    private static final String BTN_DELETE = "Удалить";
    private static final String DEFAULT_SLOTS_STR = "1,2,3,4,5";
    private static final String LABEL_WINDOWS = "Окна:";
    private static final String LABEL_FACULTY = "Факультет:";
    private static final String LABEL_COURSE = "Курс:";
    private static final String LABEL_SPECIALTY = "Специальность:";
    private static final String LABEL_GROUP_NAME = "Название группы:";
    private static final String LABEL_STUDENTS_COUNT = "Всего студентов:";
    private static final String LABEL_ROOM_NUM = "Номер аудитории:";
    private static final String LABEL_ROOM_CAT = "Категория аудитории:";
    private static final String LABEL_ROOM_CAP = "Вместимость (мест):";
    private static final String LABEL_ROOM_TYPES = "Типы:";
    private static final String LABEL_TEACHER_FIO = "ФИО преподавателя:";
    private static final String LABEL_AVAIL_DAYS = "Доступные дни (1=Пн..6=Сб):";
    private static final String LABEL_AVAIL_PAIRS = "Доступные пары в эти дни:";

    private static final String CAT_ANY = "Любая";
    private static final String CAT_LECTURE = "Лекционный зал";
    private static final String CAT_COMP = "Компьютерный класс";
    private static final String CAT_CHEM = "Химическая лаборатория";
    private static final String CAT_PHYS = "Физическая лаборатория";
    private static final String CAT_STD = "Стандартная";
    private static final String CAT_SPORT = "Спортивный зал";

    private static final String[] ROOM_CATEGORIES = {
            CAT_LECTURE, CAT_COMP, CAT_CHEM, CAT_PHYS, CAT_STD, CAT_SPORT
    };
    private static final String[] SUBJECT_CATEGORIES = {
            CAT_ANY, CAT_LECTURE, CAT_COMP, CAT_CHEM, CAT_PHYS, CAT_STD, CAT_SPORT
    };

    private static final List<String> BRGTU_FACULTIES = List.of(
            "Факультет электронно-информационных систем (ФЭИС)",
            "Экономический факультет (ЭФ)",
            "Машиностроительный факультет (МСФ)",
            "Архитектурно-строительный факультет (АСФ)",
            "Факультет инженерных систем и экологии (ФИСЭ)"
    );

    private static class SlotRenderOptions {
        final int day;
        final int num;
        final String groupIdHint;
        final int fontSize;
        final boolean compactMatrix;

        SlotRenderOptions(int day, int num, String groupIdHint, int fontSize, boolean compactMatrix) {
            this.day = day;
            this.num = num;
            this.groupIdHint = groupIdHint;
            this.fontSize = fontSize;
            this.compactMatrix = compactMatrix;
        }
    }

    private final transient GlobalSettings settings;
    private final transient ScheduleContext context;
    private final transient JsonStorageService storage;
    private final transient ScheduleValidator validator = new ScheduleValidator();
    private final transient ScheduleGenerator generator = new ScheduleGenerator();

    private CardLayout navLayout;
    private JPanel navCards;
    private final JPanel facultiesPanel;
    private final JPanel coursesPanel;
    private JPanel specialtiesPanel;
    private String selectedFaculty = null;
    private Integer selectedCourse = null;
    private String selectedSpecialty = null;
    private JPanel breadcrumbPanel;
    private JLabel sheetHeaderLabel;
    private JPanel gridContainer;

    private JComboBox<String> groupFilterBox;
    private JComboBox<String> teacherFilterBox;
    private final JComboBox<String> typeFilterBox;

    private JLabel statusLabel;
    private JLabel zoomLabel;
    private JSlider zoomSlider;
    private JLabel universityBanner;
    private JButton autoBtn;
    private JButton themeToggleBtn;

    private transient Runnable refreshLogsAction;

    private double zoomFactor = 1.0;
    private static final int  CURRENT_FONT_SIZE = 12;
    private int gridGap = 4;
    private String universityTitle = "БрГТУ — Брестский государственный технический университет";
    private Color accentColor = new Color(124, 58, 237);
    private Color headerBg = new Color(243, 232, 255);
    private Color headerFg = new Color(76, 29, 149);
    private Color cardBg = Color.WHITE;
    private boolean isDarkTheme = false;

    public MainWindow(GlobalSettings settings, ScheduleContext context, JsonStorageService storage) {
        this.settings = settings;
        this.context = context;
        this.storage = storage;
        this.facultiesPanel = new JPanel(new BorderLayout(12, 12));
        this.coursesPanel = new JPanel(new BorderLayout(12, 12));
        this.typeFilterBox = new JComboBox<>(new String[]{
                "Все типы пар", "Только Лекции", "Только Практики", "Только Лабораторные"
        });

        ToolTipManager.sharedInstance().setInitialDelay(120);
        ToolTipManager.sharedInstance().setDismissDelay(15000);
        setTitle("SmartSchedule БрГТУ — Расписание учебных занятий");
        setSize(1360, 860);
        setLocationRelativeTo(null);
        setDefaultCloseOperation(WindowConstants.DO_NOTHING_ON_CLOSE);
        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                try {
                    context.addLog(LOG_SYSTEM, "Сохранение данных и закрытие программы");
                    storage.saveGlobalSettings(settings, new File("data/global_settings.json"));
                    storage.saveScheduleContext(context, new File("data/schedule_demo.json"));
                } catch (Exception ex) {
                    LOGGER.log(Level.SEVERE, "Ошибка сохранения данных при закрытии", ex);
                }
                System.exit(0);
            }
        });

        setLayout(new BorderLayout());
        add(createBannerPanel(), BorderLayout.NORTH);

        JTabbedPane tabs = new JTabbedPane();
        tabs.setFont(new Font(FONT_NAME, Font.BOLD, 13));
        tabs.addTab("Расписание БрГТУ", createNavigationPortal());
        tabs.addTab("Справочники", createDictionariesTab());
        tabs.addTab("Экспорт и отчёты", createExportTab());
        tabs.addTab("Журнал действий", createLogsTab());
        tabs.addTab(LOG_SETTINGS, createSettingsTab());
        tabs.addChangeListener(e -> {
            if (tabs.getSelectedIndex() == 3 && refreshLogsAction != null) {
                refreshLogsAction.run();
            }
        });

        add(tabs, BorderLayout.CENTER);
        add(createStatusBar(), BorderLayout.SOUTH);
        context.addLog(LOG_SYSTEM, "Запуск приложения SmartSchedule БрГТУ");
        rebuildFacultiesScreen();
    }

    private JPanel createBannerPanel() {
        JPanel bannerPanel = new JPanel(new BorderLayout());
        bannerPanel.setBorder(new EmptyBorder(8, 16, 4, 16));
        universityBanner = new JLabel(universityTitle);
        universityBanner.setFont(new Font(FONT_NAME, Font.BOLD, 16));
        universityBanner.setForeground(accentColor);
        bannerPanel.add(universityBanner, BorderLayout.WEST);

        themeToggleBtn = new JButton("Тёмная тема");
        themeToggleBtn.setFont(new Font(FONT_NAME, Font.BOLD, 12));
        themeToggleBtn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        themeToggleBtn.addActionListener(e -> toggleTheme());
        bannerPanel.add(themeToggleBtn, BorderLayout.EAST);
        return bannerPanel;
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
            LOGGER.log(Level.WARNING, "Ошибка переключения темы", ex);
        }
    }

    private JPanel createStatusBar() {
        JPanel bar = new JPanel(new BorderLayout(12, 0));
        bar.setBorder(new EmptyBorder(6, 14, 6, 14));
        statusLabel = new JLabel("Готово к работе");
        statusLabel.setFont(new Font(FONT_NAME, Font.BOLD,  CURRENT_FONT_SIZE));
        bar.add(statusLabel, BorderLayout.WEST);
        JPanel zoomPanel = new JPanel(new FlowLayout(FlowLayout.RIGHT, 6, 0));
        JLabel zTitle = new JLabel("Масштаб сетки:");
        zTitle.setFont(new Font(FONT_NAME, Font.PLAIN, 11));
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
        zoomLabel.setFont(new Font(FONT_NAME, Font.BOLD, 11));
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

    private JPanel createNavigationPortal() {
        navLayout = new CardLayout();
        navCards = new JPanel(navLayout);
        facultiesPanel.setBorder(new EmptyBorder(20, 24, 20, 24));
        coursesPanel.setBorder(new EmptyBorder(20, 24, 20, 24));
        specialtiesPanel = new JPanel(new BorderLayout(12, 12));
        specialtiesPanel.setBorder(new EmptyBorder(20, 24, 20, 24));
        JPanel scheduleScreen = createScheduleTab();
        navCards.add(facultiesPanel, CARD_FACULTIES);
        navCards.add(coursesPanel, CARD_COURSES);
        navCards.add(specialtiesPanel, CARD_SPECIALTIES);
        navCards.add(scheduleScreen, CARD_GRID);
        navLayout.show(navCards, CARD_FACULTIES);
        return navCards;
    }

    private JLabel createWebLink(String text, boolean isCurrent, Runnable onClick) {
        JLabel link = new JLabel(text);
        Font base = new Font(FONT_NAME, isCurrent ? Font.BOLD : Font.PLAIN,  CURRENT_FONT_SIZE + 1);
        if (isCurrent || onClick == null) {
            link.setFont(base);
        } else {
            Map<TextAttribute, Object> attrs = new HashMap<>(base.getAttributes());
            attrs.put(TextAttribute.UNDERLINE, TextAttribute.UNDERLINE_ON);
            link.setFont(base.deriveFont(attrs));
            link.setForeground(accentColor);
            link.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            link.addMouseListener(new MouseAdapter() {
                @Override
                public void mouseClicked(MouseEvent e) { onClick.run(); }
                @Override
                public void mouseEntered(MouseEvent e) { link.setForeground(accentColor.darker()); }
                @Override
                public void mouseExited(MouseEvent e) { link.setForeground(accentColor); }
            });
        }
        return link;
    }

    private JPanel buildWebBreadcrumbs(String activeStep) {
        JPanel crumbs = new JPanel(new FlowLayout(FlowLayout.LEFT, 6, 4));
        crumbs.add(createWebLink("БрГТУ (Все факультеты)", CARD_FACULTIES.equals(activeStep), () -> {
            selectedFaculty = null;
            selectedCourse = null;
            selectedSpecialty = null;
            rebuildFacultiesScreen();
            navLayout.show(navCards, CARD_FACULTIES);
        }));
        if (selectedFaculty != null) {
            crumbs.add(new JLabel(" / "));
            crumbs.add(createWebLink(selectedFaculty, CARD_COURSES.equals(activeStep), () -> {
                selectedCourse = null;
                selectedSpecialty = null;
                rebuildCoursesScreen();
                navLayout.show(navCards, CARD_COURSES);
            }));
        }
        if (selectedCourse != null) {
            crumbs.add(new JLabel(" / "));
            crumbs.add(createWebLink(selectedCourse + " курс", CARD_SPECIALTIES.equals(activeStep), () -> {
                selectedSpecialty = null;
                rebuildSpecialtiesScreen();
                navLayout.show(navCards, CARD_SPECIALTIES);
            }));
        }
        if (selectedSpecialty != null) {
            crumbs.add(new JLabel(" / "));
            crumbs.add(createWebLink(selectedSpecialty, true, null));
        } else if (CARD_GRID.equals(activeStep)) {
            crumbs.add(new JLabel(" / "));
            crumbs.add(createWebLink("Сводная сетка", true, null));
        }
        return crumbs;
    }

    private void rebuildFacultiesScreen() {
        facultiesPanel.removeAll();
        JPanel topBox = new JPanel(new BorderLayout(0, 6));
        topBox.add(buildWebBreadcrumbs(CARD_FACULTIES), BorderLayout.NORTH);
        JLabel title = new JLabel(HTML_BOLD_OPEN + "Выберите факультет БрГТУ<br>Нажмите на раздел факультета, чтобы перейти к выбору курса и специальности" + HTML_CLOSE);
        title.setFont(new Font(FONT_NAME, Font.PLAIN,  CURRENT_FONT_SIZE + 2));
        topBox.add(title, BorderLayout.CENTER);
        facultiesPanel.add(topBox, BorderLayout.NORTH);
        Set<String> allFacs = new LinkedHashSet<>(BRGTU_FACULTIES);
        for (StudentGroup g : context.getGroups()) {
            if (g.getFaculty() != null && !g.getFaculty().isBlank()) allFacs.add(g.getFaculty());
        }
        JPanel cardsGrid = new JPanel(new GridLayout(0, 2, 16, 16));
        for (String fac : allFacs) {
            long grpCount = context.getGroups().stream().filter(g -> Objects.equals(g.getFaculty(), fac)).count();
            JButton btn = createNavCardButton(HTML_BOLD_OPEN + fac + "<br><br>Групп в базе: " + grpCount + HTML_CLOSE, 420, 95, false);
            btn.addActionListener(e -> {
                selectedFaculty = fac;
                selectedCourse = null;
                selectedSpecialty = null;
                rebuildCoursesScreen();
                navLayout.show(navCards, CARD_COURSES);
            });
            cardsGrid.add(btn);
        }
        JButton allUnivBtn = createNavCardButton(HTML_BOLD_OPEN + "Сводное расписание всего БрГТУ<br><br>Все факультеты, курсы и специальности" + HTML_CLOSE, 420, 95, true);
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
        topBox.add(buildWebBreadcrumbs(CARD_COURSES), BorderLayout.NORTH);
        topBox.add(new JLabel(HTML_BOLD_OPEN + selectedFaculty + " — выберите курс" + HTML_CLOSE), BorderLayout.CENTER);
        coursesPanel.add(topBox, BorderLayout.NORTH);
        int maxCourse = Math.max(4, context.getGroups().stream()
                .filter(g -> Objects.equals(g.getFaculty(), selectedFaculty))
                .mapToInt(StudentGroup::getCourse)
                .max().orElse(4));
        JPanel grid = new JPanel(new GridLayout(2, 3, 16, 16));
        for (int c = 1; c <= maxCourse; c++) {
            final int courseNum = c;
            List<StudentGroup> courseGroups = context.getGroups().stream()
                    .filter(g -> Objects.equals(g.getFaculty(), selectedFaculty) && g.getCourse() == courseNum)
                    .toList();
            String preview = courseGroups.isEmpty() ? "Группы пока не добавлены"
                    : String.join(", ", courseGroups.stream().map(StudentGroup::getName).toList());
            JButton cBtn = createNavCardButton(
                    HTML_BOLD_OPEN + courseNum + " курс<br><br>Групп: " + courseGroups.size() + "<br>" + preview + HTML_CLOSE,
                    300, 120, false);
            cBtn.addActionListener(e -> {
                selectedCourse = courseNum;
                selectedSpecialty = null;
                rebuildSpecialtiesScreen();
                navLayout.show(navCards, CARD_SPECIALTIES);
            });
            grid.add(cBtn);
        }
        JButton allCoursesBtn = createNavCardButton(
                HTML_BOLD_OPEN + "Все курсы факультета<br><br>Открыть сводную сетку факультета" + HTML_CLOSE,
                300, 120, true);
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
        topBox.add(buildWebBreadcrumbs(CARD_SPECIALTIES), BorderLayout.NORTH);
        topBox.add(new JLabel(HTML_BOLD_OPEN + selectedFaculty + " (" + selectedCourse + " курс) — выберите специальность" + HTML_CLOSE), BorderLayout.CENTER);
        specialtiesPanel.add(topBox, BorderLayout.NORTH);
        Set<String> specs = new LinkedHashSet<>();
        for (StudentGroup g : context.getGroups()) {
            if (Objects.equals(g.getFaculty(), selectedFaculty) && g.getCourse() == selectedCourse) {
                specs.add(resolveGroupSpecialty(g));
            }
        }
        JPanel grid = new JPanel(new GridLayout(0, 2, 16, 16));
        for (String spec : specs) {
            List<StudentGroup> specGroups = context.getGroups().stream()
                    .filter(g -> Objects.equals(g.getFaculty(), selectedFaculty)
                            && g.getCourse() == selectedCourse
                            && Objects.equals(resolveGroupSpecialty(g), spec))
                    .toList();
            String grpNames = String.join(", ", specGroups.stream().map(StudentGroup::getName).toList());
            JButton sBtn = createNavCardButton(
                    HTML_BOLD_OPEN + spec + "<br><br>Группы: " + grpNames + HTML_CLOSE,
                    420, 105, false);
            sBtn.addActionListener(e -> {
                selectedSpecialty = spec;
                openGridForCurrentSelection();
            });
            grid.add(sBtn);
        }
        JButton allSpecsBtn = createNavCardButton(
                HTML_BOLD_OPEN + "Все специальности " + selectedCourse + " курса<br><br>Показать все группы курса на одной сетке" + HTML_CLOSE,
                420, 105, true);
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

    private String resolveGroupSpecialty(StudentGroup g) {
        return (g.getSpecialty() != null && !g.getSpecialty().isBlank()) ? g.getSpecialty() : "Общая специальность";
    }

    private JButton createNavCardButton(String htmlText, int w, int h, boolean primary) {
        JButton btn = new JButton(htmlText);
        btn.setPreferredSize(new Dimension(w, h));
        btn.setBackground(primary ? accentColor : headerBg);
        btn.setForeground(primary ? Color.WHITE : headerFg);
        btn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        return btn;
    }

    private void openGridForCurrentSelection() {
        breadcrumbPanel.removeAll();
        breadcrumbPanel.add(buildWebBreadcrumbs(CARD_GRID));
        breadcrumbPanel.revalidate();
        breadcrumbPanel.repaint();
        updateFilterBoxes();
        refreshGrid();
        navLayout.show(navCards, CARD_GRID);
    }

    private JPanel createScheduleTab() {
        JPanel panel = new JPanel(new BorderLayout(6, 6));
        panel.setBorder(new EmptyBorder(6, 10, 8, 10));
        breadcrumbPanel = new JPanel(new FlowLayout(FlowLayout.LEFT, 0, 0));
        breadcrumbPanel.add(buildWebBreadcrumbs(CARD_GRID));
        JPanel topBar = buildScheduleTopBar();
        sheetHeaderLabel = new JLabel("РАСПИСАНИЕ ЗАНЯТИЙ", SwingConstants.CENTER);
        sheetHeaderLabel.setFont(new Font(FONT_NAME, Font.BOLD,  CURRENT_FONT_SIZE + 3));
        sheetHeaderLabel.setBorder(new EmptyBorder(4, 0, 4, 0));
        JPanel northContainer = new JPanel(new BorderLayout());
        northContainer.add(breadcrumbPanel, BorderLayout.NORTH);
        northContainer.add(topBar, BorderLayout.CENTER);
        northContainer.add(sheetHeaderLabel, BorderLayout.SOUTH);
        gridContainer = new JPanel();
        JScrollPane gridScrollPane = new JScrollPane(gridContainer);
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

    private JPanel buildScheduleTopBar() {
        JPanel topBar = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 4));
        groupFilterBox = new JComboBox<>();
        groupFilterBox.addActionListener(e -> refreshGrid());
        teacherFilterBox = new JComboBox<>();
        teacherFilterBox.addActionListener(e -> refreshGrid());
        typeFilterBox.addActionListener(e -> refreshGrid());
        autoBtn = new JButton("Автосоставление");
        autoBtn.setBackground(accentColor);
        autoBtn.setForeground(Color.WHITE);
        autoBtn.setFont(new Font(FONT_NAME, Font.BOLD,  CURRENT_FONT_SIZE));
        autoBtn.addActionListener(e -> runAutoGenerate());
        JButton clearUnpinnedBtn = new JButton("Очистить незакреплённые");
        clearUnpinnedBtn.setToolTipText("Удалить все пары, кроме жёстко закреплённых (📌)");
        clearUnpinnedBtn.addActionListener(e -> {
            int before = context.getLessons().size();
            context.getLessons().removeIf(l -> !l.isPinned());
            int removed = before - context.getLessons().size();
            context.addLog(LOG_GRID, "Очищены незакреплённые пары (удалено: " + removed + ")");
            refreshGrid();
        });
        JButton clearAllBtn = new JButton("Очистить всё");
        clearAllBtn.addActionListener(e -> {
            context.getLessons().clear();
            context.addLog(LOG_GRID, "Полная очистка расписания");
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
        return topBar;
    }

    private void runAutoGenerate() {
        if (context.getSubjects().isEmpty()) {
            JOptionPane.showMessageDialog(this, "Сначала добавьте учебную нагрузку во вкладке «Справочники -> Учебная нагрузка»!");
            return;
        }
        boolean ok = generator.autoGenerate(context, settings);
        refreshGrid();
        if (!ok) {
            JOptionPane.showMessageDialog(this, "Не удалось расставить все пары без конфликтов. Проверьте ограничения.");
        }
    }

    private void updateFilterBoxes() {
        if (groupFilterBox == null || teacherFilterBox == null) return;
        groupFilterBox.removeAllItems();
        groupFilterBox.addItem(ALL_GROUPS_TEXT);
        for (StudentGroup g : getGroupsForCurrentSelection()) {
            groupFilterBox.addItem(g.getName());
        }
        teacherFilterBox.removeAllItems();
        teacherFilterBox.addItem(ALL_TEACHERS_TEXT);
        for (Teacher t : context.getTeachers()) {
            teacherFilterBox.addItem(t.getFullName());
        }
    }

    private List<StudentGroup> getGroupsForCurrentSelection() {
        List<StudentGroup> res = new ArrayList<>();
        for (StudentGroup g : context.getGroups()) {
            if (matchesCurrentHierarchy(g)) {
                res.add(g);
            }
        }
        return res;
    }

    private boolean matchesCurrentHierarchy(StudentGroup g) {
        if (g == null) return false;
        if (selectedFaculty != null && !Objects.equals(g.getFaculty(), selectedFaculty)) return false;
        if (selectedCourse != null && g.getCourse() != selectedCourse) return false;
        return selectedSpecialty == null || Objects.equals(g.getSpecialty(), selectedSpecialty);
    }

    private List<Lesson> getAllFilteredLessons() {
        List<Lesson> res = new ArrayList<>();
        String selGroup = getComboValue(groupFilterBox, ALL_GROUPS_TEXT);
        String selTeacher = getComboValue(teacherFilterBox, ALL_TEACHERS_TEXT);
        String selType = getComboValue(typeFilterBox, "Все типы пар");
        for (Lesson l : context.getLessons()) {
            if (matchesLessonFilters(l, selGroup, selTeacher, selType)) {
                res.add(l);
            }
        }
        return res;
    }

    private boolean matchesLessonFilters(Lesson l, String selGroup, String selTeacher, String selType) {
        Subject s = findSubject(l.getSubjectId());
        if (s == null) return false;
        StudentGroup g = findGroup(s.getGroupId());
        Teacher t = findTeacher(s.getTeacherId());
        if (hasActiveHierarchyFilter() && !matchesCurrentHierarchy(g)) return false;
        if (!ALL_GROUPS_TEXT.equals(selGroup) && !matchesGroupName(g, selGroup)) return false;
        if (!ALL_TEACHERS_TEXT.equals(selTeacher) && !matchesTeacherName(t, selTeacher)) return false;
        return matchesLessonTypeFilter(s.getType(), selType);
    }

    private boolean hasActiveHierarchyFilter() {
        return selectedFaculty != null || selectedCourse != null || selectedSpecialty != null;
    }

    private boolean matchesGroupName(StudentGroup g, String name) {
        return g != null && name.equals(g.getName());
    }

    private boolean matchesTeacherName(Teacher t, String name) {
        return t != null && name.equals(t.getFullName());
    }

    private boolean matchesLessonTypeFilter(LessonType type, String selType) {
        if ("Только Лекции".equals(selType)) return type == LessonType.LECTURE;
        if ("Только Практики".equals(selType)) return type == LessonType.PRACTICE;
        if ("Только Лабораторные".equals(selType)) return type == LessonType.LAB;
        return true;
    }

    private String getComboValue(JComboBox<String> box, String fallback) {
        return (box != null && box.getSelectedItem() != null) ? box.getSelectedItem().toString() : fallback;
    }

    public void refreshGrid() {
        if (gridContainer == null) return;
        gridContainer.removeAll();
        String selGroup = getComboValue(groupFilterBox, ALL_GROUPS_TEXT);
        String selTeacher = getComboValue(teacherFilterBox, ALL_TEACHERS_TEXT);
        Map<String, String> errorMap = buildConflictErrorMap();
        List<Lesson> visibleLessons = getAllFilteredLessons();
        updateStatusBarMetrics(visibleLessons, errorMap);
        List<StudentGroup> sectionGroups = getGroupsForCurrentSelection();
        boolean isSingleMode = !ALL_GROUPS_TEXT.equals(selGroup)
                || !ALL_TEACHERS_TEXT.equals(selTeacher)
                || sectionGroups.isEmpty();
        String facTitle = selectedFaculty != null ? selectedFaculty.toUpperCase() : "БрГТУ";
        if (isSingleMode) {
            sheetHeaderLabel.setText("РАСПИСАНИЕ ЗАНЯТИЙ " + facTitle + " — " + resolveSingleModeTargetName(selGroup, selTeacher));
            buildSingleGroupDayGrid(visibleLessons, errorMap, selGroup);
        } else {
            sheetHeaderLabel.setText("РАСПИСАНИЕ ЗАНЯТИЙ: " + facTitle + " (" + resolveMatrixSubtitle() + ")");
            buildCourseMatrixGrid(sectionGroups, visibleLessons, errorMap);
        }
        gridContainer.revalidate();
        gridContainer.repaint();
    }

    private Map<String, String> buildConflictErrorMap() {
        Map<String, String> errorMap = new HashMap<>();
        for (Conflict c : validator.validate(context, settings)) {
            errorMap.merge(c.getLessonId(), c.getMessage(), (a, b) -> a + "\n• " + b);
        }
        return errorMap;
    }

    private void updateStatusBarMetrics(List<Lesson> visibleLessons, Map<String, String> errorMap) {
        if (statusLabel == null) return;
        long visibleConflicts = visibleLessons.stream().filter(l -> errorMap.containsKey(l.getId())).count();
        long pinnedCount = visibleLessons.stream().filter(Lesson::isPinned).count();
        statusLabel.setText(String.format("Показано пар: %d (закреплено: %d) | Конфликтов: %d",
                visibleLessons.size(), pinnedCount, visibleConflicts));
        statusLabel.setForeground(visibleConflicts > 0 ? new Color(220, 38, 38) : accentColor);
    }

    private String resolveSingleModeTargetName(String selGroup, String selTeacher) {
        if (!ALL_GROUPS_TEXT.equals(selGroup)) return "группы " + selGroup;
        if (!ALL_TEACHERS_TEXT.equals(selTeacher)) return "преподавателя " + selTeacher;
        return "";
    }

    private String resolveMatrixSubtitle() {
        if (selectedSpecialty != null) return selectedSpecialty;
        if (selectedCourse != null) return selectedCourse + " КУРС";
        return "ВСЕ КУРСЫ";
    }

    private void buildCourseMatrixGrid(List<StudentGroup> groups, List<Lesson> visibleLessons, Map<String, String> errorMap) {
        int daysCount = settings.isSaturdayEnabled() ? 6 : 5;
        int lessonsPerDay = settings.getMaxLessonsPerDay();
        gridContainer.setLayout(new GridBagLayout());
        GridBagConstraints gbc = new GridBagConstraints();
        gbc.fill = GridBagConstraints.BOTH;
        gbc.weightx = 1.0;
        gbc.weighty = 1.0;
        gbc.insets = new Insets(1, 1, 1, 1);
        int scaledFontSize = Math.max(9, (int) Math.round( CURRENT_FONT_SIZE * zoomFactor));
        int cellMinW = (int) Math.round(150 * zoomFactor);
        int cellMinH = (int) Math.round(64 * zoomFactor);
        addHeaderCell(gbc, 0, 0, "День", scaledFontSize, 55);
        addHeaderCell(gbc, 1, 0, "Время / Пара", scaledFontSize, 95);
        for (int gIdx = 0; gIdx < groups.size(); gIdx++) {
            StudentGroup grp = groups.get(gIdx);
            addHeaderCell(gbc, 2 + gIdx, 0, HTML_BOLD_OPEN + grp.getCourse() + " курс<br>" + grp.getName() + HTML_CLOSE, scaledFontSize, cellMinW);
        }
        String[] dayNamesShort = {"", "П О Н Е Д Е Л Ь Н И К", "В Т О Р Н И К", "С Р Е Д А", "Ч Е Т В Е Р Г", "П Я Т Н И Ц А", "С У Б Б О Т А"};
        int currentRow = 1;
        for (int day = 1; day <= daysCount; day++) {
            addVerticalDayCell(gbc, currentRow, lessonsPerDay, dayNamesShort[day], scaledFontSize);
            for (int num = 1; num <= lessonsPerDay; num++) {
                addMatrixTimeCell(gbc, currentRow, num, scaledFontSize);
                SlotRenderOptions baseOpts = new SlotRenderOptions(day, num, null, scaledFontSize, true);
                addMatrixGroupCells(gbc, groups, visibleLessons, errorMap, currentRow, new Dimension(cellMinW, cellMinH), baseOpts);
                currentRow++;
            }
        }
    }

    private void addVerticalDayCell(GridBagConstraints gbc, int currentRow, int lessonsPerDay, String dayLetters, int scaledFontSize) {
        gbc.gridx = 0;
        gbc.gridy = currentRow;
        gbc.gridwidth = 1;
        gbc.gridheight = lessonsPerDay;
        gbc.weightx = 0.2;
        StringBuilder verticalDay = new StringBuilder(HTML_OPEN + "<div style='text-align:center;'>");
        for (String ch : dayLetters.split(" ")) {
            verticalDay.append(ch).append("<br>");
        }
        verticalDay.append("</div>" + HTML_CLOSE);
        JLabel dayLbl = new JLabel(verticalDay.toString(), SwingConstants.CENTER);
        dayLbl.setOpaque(true);
        dayLbl.setBackground(headerBg);
        dayLbl.setForeground(headerFg);
        dayLbl.setFont(new Font(FONT_NAME, Font.BOLD, Math.max(9, scaledFontSize - 1)));
        dayLbl.setBorder(BorderFactory.createLineBorder(accentColor, 1));
        gridContainer.add(dayLbl, gbc);
        gbc.gridheight = 1;
        gbc.weightx = 1.0;
    }

    private void addMatrixTimeCell(GridBagConstraints gbc, int currentRow, int num, int scaledFontSize) {
        gbc.gridx = 1;
        gbc.gridy = currentRow;
        gbc.weightx = 0.4;
        String time = settings.getBellSchedule().getOrDefault(num, "");
        JLabel timeLbl = new JLabel(HTML_OPEN + "<b>" + time + "</b><br>" + num + HTML_CLOSE, SwingConstants.CENTER);
        timeLbl.setOpaque(true);
        timeLbl.setBackground(headerBg);
        timeLbl.setForeground(headerFg);
        timeLbl.setFont(new Font(FONT_NAME, Font.PLAIN, Math.max(9, scaledFontSize - 1)));
        timeLbl.setBorder(BorderFactory.createLineBorder(new Color(195, 195, 210)));
        gridContainer.add(timeLbl, gbc);
        gbc.weightx = 1.0;
    }

    private void addMatrixGroupCells(GridBagConstraints gbc, List<StudentGroup> groups, List<Lesson> visibleLessons,
                                     Map<String, String> errorMap, int currentRow,
                                     Dimension cellDim, SlotRenderOptions baseOpts) {
        for (int gIdx = 0; gIdx < groups.size(); gIdx++) {
            StudentGroup grp = groups.get(gIdx);
            gbc.gridx = 2 + gIdx;
            gbc.gridy = currentRow;
            List<Lesson> slotLessons = filterSlotLessonsForGroup(visibleLessons, baseOpts.day, baseOpts.num, grp.getId());
            SlotRenderOptions opts = new SlotRenderOptions(baseOpts.day, baseOpts.num, grp.getId(), baseOpts.fontSize, true);
            JPanel cell = buildSmartSlotCell(slotLessons, errorMap, opts);
            cell.setPreferredSize(cellDim);
            cell.setBorder(BorderFactory.createLineBorder(new Color(205, 205, 220)));
            gridContainer.add(cell, gbc);
        }
    }

    private List<Lesson> filterSlotLessonsForGroup(List<Lesson> visibleLessons, int day, int num, String groupId) {
        List<Lesson> slotLessons = new ArrayList<>();
        for (Lesson l : visibleLessons) {
            if (l.getDayOfWeek() == day && l.getLessonNumber() == num) {
                Subject s = findSubject(l.getSubjectId());
                if (s != null && Objects.equals(s.getGroupId(), groupId)) {
                    slotLessons.add(l);
                }
            }
        }
        return slotLessons;
    }

    private void addHeaderCell(GridBagConstraints gbc, int x, int y, String text, int fontSize, int minW) {
        gbc.gridx = x;
        gbc.gridy = y;
        gbc.gridwidth = 1;
        gbc.gridheight = 1;
        JLabel lbl = new JLabel(text, SwingConstants.CENTER);
        lbl.setOpaque(true);
        lbl.setBackground(headerBg);
        lbl.setForeground(headerFg);
        lbl.setFont(new Font(FONT_NAME, Font.BOLD, fontSize));
        lbl.setPreferredSize(new Dimension(minW, 42));
        lbl.setBorder(BorderFactory.createLineBorder(accentColor, 1));
        gridContainer.add(lbl, gbc);
    }

    private void buildSingleGroupDayGrid(List<Lesson> visibleLessons, Map<String, String> errorMap, String selGroupName) {
        int daysCount = settings.isSaturdayEnabled() ? 6 : 5;
        int rowsCount = settings.getMaxLessonsPerDay();
        gridContainer.setLayout(new GridLayout(rowsCount + 1, daysCount + 1, gridGap, gridGap));
        int scaledFontSize = Math.max(9, (int) Math.round( CURRENT_FONT_SIZE * zoomFactor));
        Dimension cellDim = new Dimension((int) Math.round(165 * zoomFactor), (int) Math.round(86 * zoomFactor));
        String preselectedGroupId = context.getGroups().stream()
                .filter(g -> g.getName().equals(selGroupName))
                .map(StudentGroup::getId).findFirst().orElse(null);
        String[] dayNames = {"Пара / Время", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
        for (int c = 0; c <= daysCount; c++) {
            JLabel lbl = new JLabel(dayNames[c], SwingConstants.CENTER);
            lbl.setOpaque(true);
            lbl.setBackground(headerBg);
            lbl.setForeground(headerFg);
            lbl.setFont(new Font(FONT_NAME, Font.BOLD, scaledFontSize + 1));
            lbl.setBorder(BorderFactory.createLineBorder(accentColor, 1));
            gridContainer.add(lbl);
        }
        for (int num = 1; num <= rowsCount; num++) {
            String time = settings.getBellSchedule().getOrDefault(num, "");
            JLabel timeLbl = new JLabel(HTML_OPEN + "<b>" + num + " пара</b><br>" + time + HTML_CLOSE, SwingConstants.CENTER);
            timeLbl.setOpaque(true);
            timeLbl.setBackground(headerBg);
            timeLbl.setForeground(headerFg);
            timeLbl.setFont(new Font(FONT_NAME, Font.PLAIN, scaledFontSize));
            timeLbl.setBorder(BorderFactory.createLineBorder(new Color(200, 200, 215)));
            gridContainer.add(timeLbl);
            for (int day = 1; day <= daysCount; day++) {
                List<Lesson> cellLessons = new ArrayList<>();
                for (Lesson l : visibleLessons) {
                    if (l.getDayOfWeek() == day && l.getLessonNumber() == num) cellLessons.add(l);
                }
                SlotRenderOptions opts = new SlotRenderOptions(day, num, preselectedGroupId, scaledFontSize, false);
                JPanel cell = buildSmartSlotCell(cellLessons, errorMap, opts);
                cell.setPreferredSize(cellDim);
                cell.setBorder(BorderFactory.createLineBorder(new Color(210, 210, 225)));
                gridContainer.add(cell);
            }
        }
    }

    private JPanel buildSmartSlotCell(List<Lesson> slotLessons, Map<String, String> errorMap, SlotRenderOptions opts) {
        if (slotLessons.isEmpty()) {
            JPanel cell = new JPanel(new BorderLayout());
            cell.setBackground(cardBg);
            cell.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            cell.setToolTipText("Свободный слот. Кликните, чтобы назначить пару.");
            cell.addMouseListener(new MouseAdapter() {
                @Override public void mouseEntered(MouseEvent e) { cell.setBackground(isDarkTheme ? cardBg.brighter() : headerBg); }
                @Override public void mouseExited(MouseEvent e) { cell.setBackground(cardBg); }
                @Override public void mouseClicked(MouseEvent e) { openSlotDialog(opts.day, opts.num, opts.groupIdHint); }
            });
            return cell;
        }
        boolean hasWeekSplit = slotLessons.stream().anyMatch(l -> l.getWeekType() == WeekType.UPPER || l.getWeekType() == WeekType.LOWER);
        if (hasWeekSplit) {
            JPanel splitCell = new JPanel(new GridLayout(2, 1, 1, 1));
            splitCell.setBackground(new Color(180, 180, 195));
            List<Lesson> upperLessons = slotLessons.stream().filter(l -> l.getWeekType() == WeekType.UPPER || l.getWeekType() == WeekType.BOTH).toList();
            List<Lesson> lowerLessons = slotLessons.stream().filter(l -> l.getWeekType() == WeekType.LOWER || l.getWeekType() == WeekType.BOTH).toList();
            splitCell.add(buildHalfWeekPanel(upperLessons, "Верх:", errorMap, opts));
            splitCell.add(buildHalfWeekPanel(lowerLessons, "Низ:", errorMap, opts));
            return splitCell;
        }
        JPanel cell = new JPanel(new GridLayout(slotLessons.size(), 1, 1, 1));
        for (Lesson l : slotLessons) {
            cell.add(buildSingleLessonCard(l, null, errorMap, opts));
        }
        return cell;
    }

    private JPanel buildHalfWeekPanel(List<Lesson> halfLessons, String halfLabel, Map<String, String> errorMap, SlotRenderOptions opts) {
        if (halfLessons.isEmpty()) {
            JPanel emptyHalf = new JPanel(new BorderLayout());
            emptyHalf.setBackground(cardBg);
            emptyHalf.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            JLabel lbl = new JLabel(HTML_OPEN + "<i>" + halfLabel + " свободно (+)</i>" + HTML_CLOSE);
            lbl.setBorder(new EmptyBorder(1, 5, 1, 5));
            emptyHalf.add(lbl, BorderLayout.CENTER);
            emptyHalf.addMouseListener(new MouseAdapter() {
                @Override public void mouseEntered(MouseEvent e) { emptyHalf.setBackground(isDarkTheme ? cardBg.brighter() : headerBg); }
                @Override public void mouseExited(MouseEvent e) { emptyHalf.setBackground(cardBg); }
                @Override public void mouseClicked(MouseEvent e) { openSlotDialog(opts.day, opts.num, opts.groupIdHint); }
            });
            return emptyHalf;
        }
        JPanel box = new JPanel(new GridLayout(halfLessons.size(), 1, 1, 1));
        for (Lesson l : halfLessons) {
            box.add(buildSingleLessonCard(l, halfLabel, errorMap, opts));
        }
        return box;
    }

    private JPanel buildSingleLessonCard(Lesson l, String halfPrefix, Map<String, String> errorMap, SlotRenderOptions opts) {
        JPanel p = new JPanel(new BorderLayout());
        p.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        Subject s = findSubject(l.getSubjectId());
        Room r = findRoom(l.getRoomId());
        StudentGroup g = s != null ? findGroup(s.getGroupId()) : null;
        Teacher t = s != null ? findTeacher(s.getTeacherId()) : null;
        String text = formatCardHtml(l, s, r, g, t, halfPrefix, opts.compactMatrix);
        String tooltip = formatCardTooltip(l, s, r, g, t, errorMap.get(l.getId()));
        JLabel lbl = new JLabel(text);
        lbl.setFont(new Font(FONT_NAME, Font.PLAIN, Math.max(9, opts.fontSize - 1)));
        lbl.setBorder(new EmptyBorder(2, 5, 2, 5));
        p.add(lbl, BorderLayout.CENTER);
        p.setToolTipText(tooltip);
        applyCardColors(p, s, errorMap.containsKey(l.getId()));
        Color baseColor = p.getBackground();
        p.addMouseListener(new MouseAdapter() {
            @Override public void mouseEntered(MouseEvent e) { p.setBackground(isDarkTheme ? baseColor.brighter() : baseColor.darker()); }
            @Override public void mouseExited(MouseEvent e) { p.setBackground(baseColor); }
            @Override public void mouseClicked(MouseEvent e) { openSlotDialog(opts.day, opts.num, opts.groupIdHint); }
        });
        return p;
    }

    private String resolveSubgroupTag(Subject s, StudentGroup g) {
        if (s == null || s.getSubgroupId() == null || g == null) return "";
        String sgName = g.getSubgroups().stream()
                .filter(sg -> sg.getId().equals(s.getSubgroupId()))
                .map(Subgroup::getName).findFirst().orElse("Подгр.");
        return " [" + sgName + "]";
    }

    private String formatCardHtml(Lesson l, Subject s, Room r, StudentGroup g, Teacher t,
                                  String halfPrefix, boolean compactMatrix) {
        String subgroupTag = resolveSubgroupTag(s, g);
        String pinTag = l.isPinned() ? "📌 " : "";
        String streamTag = (s != null && s.getStreamId() != null) ? " [Поток: " + s.getStreamId() + "]" : "";
        String prefixHtml = (halfPrefix != null) ? "<i>" + halfPrefix + "</i> " : "";
        String subjTitle = s != null ? s.getName() : "?";
        String roomNum = r != null ? r.getNumber() : "?";
        if (compactMatrix) {
            String teacherName = t != null ? t.getFullName() : "";
            return HTML_OPEN + pinTag + prefixHtml + "<b>" + subjTitle + "</b>" + subgroupTag + streamTag + "<br>"
                    + "<small>" + teacherName + " • а." + roomNum + "</small>" + HTML_CLOSE;
        }
        String groupName = g != null ? g.getName() : "";
        return HTML_OPEN + pinTag + prefixHtml + "<b>" + subjTitle + "</b>" + subgroupTag + streamTag + "<br>"
                + groupName + " • а." + roomNum + HTML_CLOSE;
    }

    private String formatCardTooltip(Lesson l, Subject s, Room r, StudentGroup g, Teacher t, String errorMsg) {
        String subgroupTag = resolveSubgroupTag(s, g);
        String weekMode = formatLessonWeekMode(l.getWeekType());
        StringBuilder tooltip = new StringBuilder(HTML_OPEN);
        tooltip.append("<b>").append(s != null ? s.getName() : "?").append(" (").append(s != null ? s.getType() : "").append(")</b><br>")
                .append("Статус: ").append(l.isPinned() ? "Жёстко закреплена (📌)" : "Обычная (подвижная)").append("<br>")
                .append("Режим: ").append(weekMode).append("<br>")
                .append("Преподаватель: ").append(t != null ? t.getFullName() : "—").append("<br>")
                .append("Группа: ").append(g != null ? g.getName() : "—").append(subgroupTag).append("<br>")
                .append("Поток: ").append((s != null && s.getStreamId() != null) ? s.getStreamId() : "Нет").append("<br>")
                .append("Аудитория: ").append(formatRoomTooltipInfo(r)).append("<br>");
        if (errorMsg != null) {
            tooltip.append("<br><b style='color:red;'>КОНФЛИКТ:</b><br>• ").append(errorMsg).append("<br>");
        }
        tooltip.append("<br><i>Кликните, чтобы добавить, закрепить или удалить пару</i>").append(HTML_CLOSE);
        return tooltip.toString();
    }

    private String formatLessonWeekMode(WeekType wt) {
        if (wt == WeekType.UPPER) return "Верхняя неделя";
        if (wt == WeekType.LOWER) return "Нижняя неделя";
        return "Каждую неделю";
    }

    private String formatRoomTooltipInfo(Room r) {
        if (r == null) return "—";
        return r.getNumber() + " (" + r.getCategory() + ", мест: " + r.getCapacity() + ")";
    }

    private void applyCardColors(JPanel p, Subject s, boolean hasError) {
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
    }

    private void openSlotDialog(int day, int num, String groupIdHint) {
        if (context.getSubjects().isEmpty() || settings.getRooms().isEmpty()) {
            JOptionPane.showMessageDialog(this, "Сначала добавьте учебную нагрузку и аудитории во вкладке «Справочники»!");
            return;
        }
        String[] options = {"Добавить пару в слот", "Переключить закрепление (📌)", "Удалить пары из слота", "Отмена"};
        int choice = JOptionPane.showOptionDialog(this, "День " + day + SLOT_PAIR_SEP + num, "Управление слотом",
                JOptionPane.DEFAULT_OPTION, JOptionPane.QUESTION_MESSAGE, null, options, options[0]);
        if (choice == 1) {
            togglePinInSlot(day, num, groupIdHint);
        } else if (choice == 2) {
            deleteLessonsInSlot(day, num, groupIdHint);
        } else if (choice == 0) {
            addLessonToSlotDialog(day, num, groupIdHint);
        }
    }

    private void togglePinInSlot(int day, int num, String groupIdHint) {
        for (Lesson l : context.getLessons()) {
            if (l.getDayOfWeek() == day && l.getLessonNumber() == num) {
                Subject s = findSubject(l.getSubjectId());
                if (groupIdHint == null || (s != null && Objects.equals(s.getGroupId(), groupIdHint))) {
                    l.setPinned(!l.isPinned());
                    context.addLog("Фиксация", (l.isPinned() ? "Закреплена" : "Откреплена") + " пара (день " + day + SLOT_PAIR_SEP + num + ")");
                }
            }
        }
        refreshGrid();
    }

    private void deleteLessonsInSlot(int day, int num, String groupIdHint) {
        if (groupIdHint != null) {
            context.getLessons().removeIf(l -> l.getDayOfWeek() == day && l.getLessonNumber() == num
                    && findSubject(l.getSubjectId()) != null && Objects.equals(findSubject(l.getSubjectId()).getGroupId(), groupIdHint));
        } else {
            context.getLessons().removeIf(l -> l.getDayOfWeek() == day && l.getLessonNumber() == num);
        }
        context.addLog(LOG_GRID, "Удалены пары из слота (день " + day + SLOT_PAIR_SEP + num + ")");
        refreshGrid();
    }

    private void addLessonToSlotDialog(int day, int num, String groupIdHint) {
        List<Subject> candidateSubjects = getCandidateSubjectsForGroup(groupIdHint);
        JComboBox<String> subjBox = buildCandidateSubjectsCombo(candidateSubjects);
        List<Room> roomsList = new ArrayList<>(settings.getRooms());
        JComboBox<String> roomBox = buildRoomsCombo(roomsList);
        JComboBox<String> weekBox = new JComboBox<>(new String[]{
                "BOTH: Каждую неделю (целая ячейка)",
                "UPPER: Верхняя неделя (делит ячейку)",
                "LOWER: Нижняя неделя (делит ячейку)"
        });
        JCheckBox pinCheck = new JCheckBox("Жёстко закрепить пару (не двигать при автосоставлении)", true);
        syncWeekComboWithSubject(subjBox, candidateSubjects, weekBox);
        subjBox.addActionListener(ev -> syncWeekComboWithSubject(subjBox, candidateSubjects, weekBox));
        JPanel form = new JPanel(new GridLayout(4, 2, 6, 6));
        form.add(new JLabel("Учебная нагрузка:")); form.add(subjBox);
        form.add(new JLabel("Аудитория:")); form.add(roomBox);
        form.add(new JLabel("Неделя:")); form.add(weekBox);
        form.add(new JLabel("Фиксация:")); form.add(pinCheck);
        if (JOptionPane.showConfirmDialog(this, form, "Новая пара в слот", JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION) {
            int sIdx = subjBox.getSelectedIndex();
            int rIdx = roomBox.getSelectedIndex();
            if (sIdx < 0 || rIdx < 0) return;
            saveNewSlotLesson(candidateSubjects.get(sIdx), roomsList.get(rIdx).getId(), day, num,
                    WeekType.valueOf(weekBox.getSelectedItem().toString().split(":")[0]), pinCheck.isSelected());
            refreshGrid();
        }
    }

    private List<Subject> getCandidateSubjectsForGroup(String groupIdHint) {
        List<Subject> candidateSubjects = new ArrayList<>();
        for (Subject s : context.getSubjects()) {
            if (groupIdHint == null || Objects.equals(s.getGroupId(), groupIdHint)) {
                candidateSubjects.add(s);
            }
        }
        if (candidateSubjects.isEmpty()) candidateSubjects.addAll(context.getSubjects());
        return candidateSubjects;
    }

    private JComboBox<String> buildCandidateSubjectsCombo(List<Subject> candidateSubjects) {
        JComboBox<String> subjBox = new JComboBox<>();
        for (Subject s : candidateSubjects) {
            StudentGroup g = findGroup(s.getGroupId());
            String sgInfo = resolveSubgroupTag(s, g);
            String streamInfo = s.getStreamId() != null ? " [Поток: " + s.getStreamId() + "]" : "";
            subjBox.addItem(s.getName() + " (" + (g != null ? g.getName() : "?") + sgInfo + streamInfo + ")");
        }
        return subjBox;
    }

    private JComboBox<String> buildRoomsCombo(List<Room> roomsList) {
        JComboBox<String> roomBox = new JComboBox<>();
        for (Room r : roomsList) {
            roomBox.addItem("ауд. " + r.getNumber() + " [" + r.getCategory() + ", мест: " + r.getCapacity() + "]");
        }
        return roomBox;
    }

    private void syncWeekComboWithSubject(JComboBox<String> subjBox, List<Subject> candidateSubjects, JComboBox<String> weekBox) {
        int idx = subjBox.getSelectedIndex();
        if (idx < 0 || idx >= candidateSubjects.size()) return;
        WeekType pref = candidateSubjects.get(idx).getPreferredWeekType();
        if (pref == WeekType.UPPER) weekBox.setSelectedIndex(1);
        else if (pref == WeekType.LOWER) weekBox.setSelectedIndex(2);
        else weekBox.setSelectedIndex(0);
    }

    private void saveNewSlotLesson(Subject chosenSubj, String roomId, int day, int num, WeekType wt, boolean isPinned) {
        if (chosenSubj.getStreamId() != null && !chosenSubj.getStreamId().isBlank()) {
            String stId = chosenSubj.getStreamId();
            for (Subject stSubj : context.getSubjects()) {
                if (Objects.equals(stSubj.getStreamId(), stId)) {
                    context.getLessons().add(new Lesson(UUID.randomUUID().toString(), stSubj.getId(), roomId, day, num, wt, isPinned));
                }
            }
            context.addLog(LOG_GRID, "Назначена потоковая пара «" + chosenSubj.getName() + "» (поток " + stId + ", день " + day + SLOT_PAIR_SEP + num + ")");
        } else {
            context.getLessons().add(new Lesson(UUID.randomUUID().toString(), chosenSubj.getId(), roomId, day, num, wt, isPinned));
            context.addLog(LOG_GRID, "Назначена пара «" + chosenSubj.getName() + "» (день " + day + SLOT_PAIR_SEP + num + (isPinned ? ", закреплена" : "") + ")");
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
        title.setFont(new Font(FONT_NAME, Font.BOLD,  CURRENT_FONT_SIZE + 4));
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

        scopeBox.addActionListener(e -> handleExportScopeChange(scopeBox.getSelectedIndex(), targetEntityBox, docTitleField));
        targetEntityBox.addActionListener(e -> handleExportTargetChange(scopeBox.getSelectedIndex(), targetEntityBox, docTitleField));

        JButton exportExcelBtn = new JButton("Выгрузить в Excel (.xlsx)");
        exportExcelBtn.setBackground(new Color(16, 185, 129));
        exportExcelBtn.setForeground(Color.WHITE);
        exportExcelBtn.setFont(new Font(FONT_NAME, Font.BOLD,  CURRENT_FONT_SIZE));
        exportExcelBtn.addActionListener(e -> runExport(true, scopeBox.getSelectedIndex(), targetEntityBox, docTitleField.getText().trim()));

        JButton exportPdfBtn = new JButton("Выгрузить в PDF (.pdf)");
        exportPdfBtn.setBackground(accentColor);
        exportPdfBtn.setForeground(Color.WHITE);
        exportPdfBtn.setFont(new Font(FONT_NAME, Font.BOLD,  CURRENT_FONT_SIZE));
        exportPdfBtn.addActionListener(e -> runExport(false, scopeBox.getSelectedIndex(), targetEntityBox, docTitleField.getText().trim()));

        int row = 0;
        gbc.gridx = 0;
        gbc.gridy = row++;
        gbc.gridwidth = 2;
        card.add(title, gbc);
        addFormRow(card, gbc, row++, "Область выгрузки:", scopeBox);
        addFormRow(card, gbc, row++, "Выбор объекта:", targetEntityBox);
        addFormRow(card, gbc, row++, "Заголовок документа:", docTitleField);

        JPanel btnRow = new JPanel(new FlowLayout(FlowLayout.LEFT, 12, 4));
        btnRow.add(exportExcelBtn);
        btnRow.add(exportPdfBtn);
        gbc.gridx = 0;
        gbc.gridy = row;
        gbc.gridwidth = 2;
        card.add(btnRow, gbc);

        wrapper.add(card, BorderLayout.NORTH);
        return wrapper;
    }

    private void handleExportScopeChange(int idx, JComboBox<String> targetEntityBox, JTextField docTitleField) {
        targetEntityBox.removeAllItems();
        if (idx == 2) {
            fillFacultyExportTargets(targetEntityBox, docTitleField);
        } else if (idx == 3) {
            fillGroupExportTargets(targetEntityBox, docTitleField);
        } else if (idx == 4) {
            fillTeacherExportTargets(targetEntityBox, docTitleField);
        } else if (idx == 1) {
            targetEntityBox.setEnabled(false);
            docTitleField.setText("Сводное расписание БрГТУ");
        } else {
            targetEntityBox.setEnabled(false);
            docTitleField.setText(sheetHeaderLabel != null ? sheetHeaderLabel.getText() : "Расписание БрГТУ");
        }
    }

    private void fillFacultyExportTargets(JComboBox<String> targetEntityBox, JTextField docTitleField) {
        targetEntityBox.setEnabled(true);
        Set<String> facs = new LinkedHashSet<>(BRGTU_FACULTIES);
        for (StudentGroup g : context.getGroups()) {
            if (g.getFaculty() != null && !g.getFaculty().isBlank()) facs.add(g.getFaculty());
        }
        for (String f : facs) targetEntityBox.addItem(f);
        docTitleField.setText("Расписание факультета: " + targetEntityBox.getSelectedItem());
    }

    private void fillGroupExportTargets(JComboBox<String> targetEntityBox, JTextField docTitleField) {
        targetEntityBox.setEnabled(true);
        for (StudentGroup g : context.getGroups()) targetEntityBox.addItem(g.getName());
        docTitleField.setText("Расписание группы: " + targetEntityBox.getSelectedItem());
    }

    private void fillTeacherExportTargets(JComboBox<String> targetEntityBox, JTextField docTitleField) {
        targetEntityBox.setEnabled(true);
        for (Teacher t : context.getTeachers()) targetEntityBox.addItem(t.getFullName());
        docTitleField.setText("Расписание преподавателя: " + targetEntityBox.getSelectedItem());
    }

    private void handleExportTargetChange(int idx, JComboBox<String> targetEntityBox, JTextField docTitleField) {
        if (!targetEntityBox.isEnabled() || targetEntityBox.getSelectedItem() == null) return;
        String val = targetEntityBox.getSelectedItem().toString();
        if (idx == 2) docTitleField.setText("Расписание факультета: " + val);
        else if (idx == 3) docTitleField.setText("Расписание группы: " + val);
        else if (idx == 4) docTitleField.setText("Расписание преподавателя: " + val);
    }

    private List<Lesson> collectLessonsForExport(int scopeIdx, JComboBox<String> targetEntityBox) {
        if (scopeIdx == 0) return getAllFilteredLessons();
        if (scopeIdx == 1) return new ArrayList<>(context.getLessons());

        String target = targetEntityBox.getSelectedItem() != null ? targetEntityBox.getSelectedItem().toString() : "";
        List<Lesson> res = new ArrayList<>();
        for (Lesson l : context.getLessons()) {
            Subject s = findSubject(l.getSubjectId());
            if (s == null) continue;
            StudentGroup g = findGroup(s.getGroupId());
            Teacher t = findTeacher(s.getTeacherId());
            if (matchesExportTarget(scopeIdx, target, g, t)) {
                res.add(l);
            }
        }
        return res;
    }

    private boolean matchesExportTarget(int scopeIdx, String target, StudentGroup g, Teacher t) {
        if (scopeIdx == 2) return g != null && Objects.equals(g.getFaculty(), target);
        if (scopeIdx == 3) return g != null && Objects.equals(g.getName(), target);
        if (scopeIdx == 4) return t != null && Objects.equals(t.getFullName(), target);
        return false;
    }

    private void runExport(boolean isExcel, int scopeIdx, JComboBox<String> targetEntityBox, String title) {
        try {
            List<Lesson> lessons = collectLessonsForExport(scopeIdx, targetEntityBox);
            if (isExcel) {
                File out = new File("data/schedule_export.xlsx");
                new ExcelExporter().exportFiltered(context, settings, lessons, title, out);
                context.addLog("Экспорт", "Выгружен Excel-файл: " + title);
                openFileAutomatically(out);
            } else {
                File out = new File("data/schedule_export.pdf");
                new PdfExporter().exportFiltered(context, settings, lessons, title, out);
                context.addLog("Экспорт", "Выгружен PDF-файл: " + title);
                openFileAutomatically(out);
            }
        } catch (Exception ex) {
            JOptionPane.showMessageDialog(this, "Ошибка экспорта: " + ex.getMessage());
        }
    }

    // ==================== СПРАВОЧНИКИ И РЕДАКТОРЫ ====================
    private JTabbedPane createDictionariesTab() {
        JTabbedPane dictTabs = new JTabbedPane();
        dictTabs.addTab("Дисциплины (справочник)", createDisciplinesPanel());
        dictTabs.addTab(LOG_TEACHERS, createTeachersPanel());
        dictTabs.addTab("Группы и курсы", createGroupsPanel());
        dictTabs.addTab(LOG_ROOMS, createRoomsPanel());
        dictTabs.addTab("Учебная нагрузка и потоки", createSubjectsPanel());
        return dictTabs;
    }

    private JPanel createDisciplinesPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));
        DefaultTableModel model = new DefaultTableModel(
                new String[]{"ID", "Полное название дисциплины", "Сокращение", "Категория ауд. по умолчанию"}, 0) {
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

        JButton addBtn = new JButton("+ Добавить дисциплину");
        addBtn.addActionListener(e -> openDisciplineDialog(null, reload));

        JButton editBtn = new JButton(BTN_EDIT);
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) openDisciplineDialog(context.getDisciplines().get(row), reload);
        });

        JButton delBtn = new JButton(BTN_DELETE);
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                Discipline removed = context.getDisciplines().remove(row);
                context.addLog(LOG_DISCIPLINES, "Удалена дисциплина: " + removed.getName());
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

       private void openDisciplineDialog(Discipline existing, Runnable reload) {
        JTextField nameField = new JTextField(existing != null ? existing.getName() : "");
        JTextField shortField = new JTextField(existing != null ? existing.getShortName() : "");
        JComboBox<String> catBox = new JComboBox<>(SUBJECT_CATEGORIES);
        if (existing != null) {
            catBox.setSelectedItem(existing.getDefaultRoomCategory());
        }

        JPanel form = new JPanel(new GridLayout(3, 2, 6, 6));
        form.add(new JLabel("Название дисциплины:")); form.add(nameField);
        form.add(new JLabel("Краткое название:")); form.add(shortField);
        form.add(new JLabel("Категория ауд. по умолчанию:")); form.add(catBox);

        String dlgTitle = existing == null ? "Новая дисциплина в справочнике" : "Редактирование дисциплины";
        if (JOptionPane.showConfirmDialog(this, form, dlgTitle, JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                && !nameField.getText().isBlank()) {
            String name = nameField.getText().trim();
            String sh = shortField.getText().isBlank() ? name : shortField.getText().trim();
            saveDiscipline(existing, name, sh, (String) catBox.getSelectedItem());
            reload.run();
        }
    }

    private void saveDiscipline(Discipline existing, String name, String shortName, String category) {
        if (existing == null) {
            context.getDisciplines().add(new Discipline("d" + System.currentTimeMillis(), name, shortName, category));
            context.addLog(LOG_DISCIPLINES, "Добавлена дисциплина: " + name);
            return;
        }
        existing.setName(name);
        existing.setShortName(shortName);
        existing.setDefaultRoomCategory(category);
        for (Subject s : context.getSubjects()) {
            if (Objects.equals(s.getDisciplineId(), existing.getId())) {
                s.setName(name);
            }
        }
        context.addLog(LOG_DISCIPLINES, "Изменена дисциплина: " + name);
        refreshGrid();
    }


    private JPanel createTeachersPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));
        DefaultTableModel model = new DefaultTableModel(new String[]{"ID", LABEL_TEACHER_FIO, "Форточки", "Доступные дни/пары"}, 0) {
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
        addBtn.addActionListener(e -> openTeacherDialog(null, reload));

        JButton editBtn = new JButton(BTN_EDIT);
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) openTeacherDialog(context.getTeachers().get(row), reload);
        });

        JButton delBtn = new JButton(BTN_DELETE);
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                Teacher removed = context.getTeachers().remove(row);
                context.addLog(LOG_TEACHERS, "Удалён преподаватель: " + removed.getFullName());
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

    private void openTeacherDialog(Teacher existing, Runnable reload) {
        String daysInit = DEFAULT_SLOTS_STR;
        String pairsInit = DEFAULT_SLOTS_STR;
        if (existing != null && existing.getAvailableSlots() != null && !existing.getAvailableSlots().isEmpty()) {
            daysInit = String.join(",", existing.getAvailableSlots().keySet().stream().map(String::valueOf).toList());
            List<Integer> firstPairs = existing.getAvailableSlots().values().iterator().next();
            pairsInit = String.join(",", firstPairs.stream().map(String::valueOf).toList());
        }
        JTextField nameField = new JTextField(existing != null ? existing.getFullName() : "");
        JCheckBox winBox = new JCheckBox("Разрешить форточки (окна между парами)", existing != null && existing.isAllowWindows());
        JTextField daysField = new JTextField(daysInit);
        JTextField pairsField = new JTextField(pairsInit);
        JPanel form = new JPanel(new GridLayout(4, 2, 6, 6));
        form.add(new JLabel(LABEL_TEACHER_FIO)); form.add(nameField);
        form.add(new JLabel(LABEL_AVAIL_DAYS)); form.add(daysField);
        form.add(new JLabel(LABEL_AVAIL_PAIRS)); form.add(pairsField);
        form.add(new JLabel(LABEL_WINDOWS)); form.add(winBox);
        String dlgTitle = existing == null ? "Новый преподаватель" : "Редактирование преподавателя";
        if (JOptionPane.showConfirmDialog(this, form, dlgTitle, JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                && !nameField.getText().isBlank()) {
            Map<Integer, List<Integer>> slots = parseTeacherSlots(daysField.getText(), pairsField.getText());
            String name = nameField.getText().trim();
            if (existing == null) {
                context.getTeachers().add(new Teacher("t" + System.currentTimeMillis(), name, winBox.isSelected(), slots));
                context.addLog(LOG_TEACHERS, "Добавлен преподаватель: " + name);
            } else {
                existing.setFullName(name);
                existing.setAllowWindows(winBox.isSelected());
                existing.setAvailableSlots(slots);
                context.addLog(LOG_TEACHERS, "Изменены данные преподавателя: " + name);
                refreshGrid();
            }
            reload.run();
            updateFilterBoxes();
        }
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
        } catch (Exception ignored) {
            // Игнорируем некорректный формат слотов
        }
        return slots;
    }

    private JPanel createGroupsPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));
        DefaultTableModel model = new DefaultTableModel(
                new String[]{"ID", "Факультет", "Курс", "Специальность", "Группа", "Студентов", "Подгруппы", "Форточки"}, 0) {
            @Override public boolean isCellEditable(int row, int column) { return false; }
        };
        JTable table = new JTable(model);
        table.setRowHeight(26);
        Runnable reload = () -> {
            model.setRowCount(0);
            for (StudentGroup g : context.getGroups()) {
                String sgText = g.getSubgroups().isEmpty() ? "Нет" : g.getSubgroups().size() + " шт. ("
                        + String.join(", ", g.getSubgroups().stream().map(Subgroup::getName).toList()) + ")";
                model.addRow(new Object[]{g.getId(), g.getFaculty(), g.getCourse() + " курс", g.getSpecialty(),
                        g.getName(), g.getTotalStudents(), sgText, g.isAllowWindows() ? "Да" : "Нет"});
            }
        };
        reload.run();

        JButton addBtn = new JButton("+ Добавить группу");
        addBtn.addActionListener(e -> openGroupDialog(null, reload));

        JButton editBtn = new JButton(BTN_EDIT);
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) openGroupDialog(context.getGroups().get(row), reload);
        });

        JButton promoteBtn = new JButton("Перевести все группы на +1 курс");
        promoteBtn.setBackground(accentColor);
        promoteBtn.setForeground(Color.WHITE);
        promoteBtn.addActionListener(e -> promoteGroupsToNextCourse(reload));

        JButton delBtn = new JButton(BTN_DELETE);
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) deleteStudentGroup(row, reload);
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

    private void openGroupDialog(StudentGroup existing, Runnable reload) {
        JComboBox<String> facBox = new JComboBox<>(BRGTU_FACULTIES.toArray(new String[0]));
        facBox.setEditable(true);
        if (existing != null) facBox.setSelectedItem(existing.getFaculty());
        JComboBox<Integer> courseBox = new JComboBox<>(new Integer[]{1, 2, 3, 4, 5});
        if (existing != null) courseBox.setSelectedItem(existing.getCourse());
        JTextField specField = new JTextField(existing != null ? existing.getSpecialty() : "Программное обеспечение информационных технологий");
        JTextField nameField = new JTextField(existing != null ? existing.getName() : "ПО-20/26");
        JTextField countField = new JTextField(existing != null ? String.valueOf(existing.getTotalStudents()) : "28");
        JCheckBox splitSubgroups = new JCheckBox("Разделить на Подгруппу А и Подгруппу Б", true);
        JCheckBox winBox = new JCheckBox("Разрешить форточки у группы", existing != null && existing.isAllowWindows());
        JPanel form = new JPanel(new GridLayout(existing == null ? 7 : 6, 2, 6, 6));
        form.add(new JLabel(LABEL_FACULTY)); form.add(facBox);
        form.add(new JLabel(LABEL_COURSE)); form.add(courseBox);
        form.add(new JLabel(LABEL_SPECIALTY)); form.add(specField);
        form.add(new JLabel(LABEL_GROUP_NAME)); form.add(nameField);
        form.add(new JLabel(LABEL_STUDENTS_COUNT)); form.add(countField);
        if (existing == null) {
            form.add(new JLabel("Деление:")); form.add(splitSubgroups);
        }
        form.add(new JLabel(LABEL_WINDOWS)); form.add(winBox);
        String dlgTitle = existing == null ? "Новая группа" : "Редактирование группы";
        if (JOptionPane.showConfirmDialog(this, form, dlgTitle, JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                && !nameField.getText().isBlank()) {
            StudentGroup data = new StudentGroup(
                    existing != null ? existing.getId() : "g" + System.currentTimeMillis(),
                    nameField.getText().trim(),
                    facBox.getSelectedItem().toString().trim(),
                    (Integer) courseBox.getSelectedItem(),
                    specField.getText().trim(),
                    Integer.parseInt(countField.getText().trim()),
                    winBox.isSelected(),
                    new ArrayList<>()
            );
            applyGroupSave(existing, data, splitSubgroups.isSelected(), reload);
        }
    }

    private void applyGroupSave(StudentGroup existing, StudentGroup data, boolean split, Runnable reload) {
        if (existing == null) {
            if (split) {
                int half = data.getTotalStudents() / 2;
                data.getSubgroups().add(new Subgroup("sgA_" + System.currentTimeMillis(), "Подгруппа А", half));
                data.getSubgroups().add(new Subgroup("sgB_" + System.currentTimeMillis(), "Подгруппа Б", data.getTotalStudents() - half));
            }
            context.getGroups().add(data);
            context.addLog(LOG_GROUPS, "Добавлена группа: " + data.getName());
        } else {
            existing.setFaculty(data.getFaculty());
            existing.setCourse(data.getCourse());
            existing.setSpecialty(data.getSpecialty());
            existing.setName(data.getName());
            existing.setTotalStudents(data.getTotalStudents());
            existing.setAllowWindows(data.isAllowWindows());
            context.addLog(LOG_GROUPS, "Изменена группа: " + data.getName());
            refreshGrid();
        }
        reload.run();
        rebuildFacultiesScreen();
        updateFilterBoxes();
    }

    private void promoteGroupsToNextCourse(Runnable reload) {
        if (context.getGroups().isEmpty()) return;
        String[] opts = {"Перевести (+1 курс, выпускников 5+ удалить)", "Перевести (+1 курс без удаления)", "Отмена"};
        int ans = JOptionPane.showOptionDialog(this,
                "Перевод учебного года: увеличить номер курса у всех групп?",
                "Перевод на следующий курс", JOptionPane.DEFAULT_OPTION, JOptionPane.QUESTION_MESSAGE, null, opts, opts[0]);
        if (ans != 0 && ans != 1) return;
        List<StudentGroup> graduated = new ArrayList<>();
        for (StudentGroup g : context.getGroups()) {
            g.setCourse(g.getCourse() + 1);
            g.setName(g.getName().replaceFirst("-(\\d)", "-" + g.getCourse()));
            if (ans == 0 && g.getCourse() > 5) graduated.add(g);
        }
        removeGraduatedGroups(graduated);
        context.addLog("Учебный год", "Выполнен перевод групп на +1 курс (выпущено групп: " + graduated.size() + ")");
        reload.run();
        rebuildFacultiesScreen();
        updateFilterBoxes();
        refreshGrid();
    }

    private void removeGraduatedGroups(List<StudentGroup> graduated) {
        if (graduated.isEmpty()) return;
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

    private void deleteStudentGroup(int row, Runnable reload) {
        StudentGroup removed = context.getGroups().remove(row);
        List<String> subjIdsToRemove = context.getSubjects().stream()
                .filter(s -> Objects.equals(s.getGroupId(), removed.getId()))
                .map(Subject::getId).toList();
        context.getLessons().removeIf(l -> subjIdsToRemove.contains(l.getSubjectId()));
        context.getSubjects().removeIf(s -> Objects.equals(s.getGroupId(), removed.getId()));
        context.addLog(LOG_GROUPS, "Удалена группа: " + removed.getName());
        reload.run();
        rebuildFacultiesScreen();
        updateFilterBoxes();
        refreshGrid();
    }

    private JPanel createRoomsPanel() {
        JPanel p = new JPanel(new BorderLayout(6, 6));
        p.setBorder(new EmptyBorder(8, 8, 8, 8));
        DefaultTableModel model = new DefaultTableModel(new String[]{"ID", "Номер", LABEL_ROOM_CAT, "Вместимость", "Разрешённые типы пар"}, 0) {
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

        JButton addBtn = new JButton("+ Добавить аудиторию");
        addBtn.addActionListener(e -> openRoomDialog(null, reload));

        JButton editBtn = new JButton(BTN_EDIT);
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) openRoomDialog(settings.getRooms().get(row), reload);
        });

        JButton delBtn = new JButton(BTN_DELETE);
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                Room removed = settings.getRooms().remove(row);
                context.addLog(LOG_ROOMS, "Удалена аудитория: " + removed.getNumber());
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

    private void openRoomDialog(Room existing, Runnable reload) {
        JTextField numField = new JTextField(existing != null ? existing.getNumber() : "");
        JComboBox<String> catBox = new JComboBox<>(ROOM_CATEGORIES);
        if (existing != null) catBox.setSelectedItem(existing.getCategory());
        JTextField capField = new JTextField(existing != null ? String.valueOf(existing.getCapacity()) : "30");
        JCheckBox lecCheck = new JCheckBox("Лекции (LECTURE)", existing == null || existing.getAllowedTypes().contains(LessonType.LECTURE));
        JCheckBox pracCheck = new JCheckBox("Практики (PRACTICE)", existing == null || existing.getAllowedTypes().contains(LessonType.PRACTICE));
        JCheckBox labCheck = new JCheckBox("Лабораторные (LAB)", existing != null && existing.getAllowedTypes().contains(LessonType.LAB));
        JPanel form = new JPanel(new GridLayout(6, 2, 6, 6));
        form.add(new JLabel(LABEL_ROOM_NUM)); form.add(numField);
        form.add(new JLabel(LABEL_ROOM_CAT)); form.add(catBox);
        form.add(new JLabel(LABEL_ROOM_CAP)); form.add(capField);
        form.add(new JLabel(LABEL_ROOM_TYPES)); form.add(lecCheck);
        form.add(new JLabel("")); form.add(pracCheck);
        form.add(new JLabel("")); form.add(labCheck);
        String dlgTitle = existing == null ? "Новая аудитория" : "Редактирование аудитории";
        if (JOptionPane.showConfirmDialog(this, form, dlgTitle, JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION
                && !numField.getText().isBlank()) {
            List<LessonType> types = collectSelectedLessonTypes(lecCheck.isSelected(), pracCheck.isSelected(), labCheck.isSelected());
            String num = numField.getText().trim();
            String cat = (String) catBox.getSelectedItem();
            int cap = Integer.parseInt(capField.getText().trim());
            if (existing == null) {
                settings.getRooms().add(new Room("r" + System.currentTimeMillis(), num, cat, cap, types));
                context.addLog(LOG_ROOMS, "Добавлена аудитория: " + num);
            } else {
                existing.setNumber(num);
                existing.setCategory(cat);
                existing.setCapacity(cap);
                existing.setAllowedTypes(types);
                context.addLog(LOG_ROOMS, "Изменена аудитория: " + num);
                refreshGrid();
            }
            reload.run();
        }
    }

    private List<LessonType> collectSelectedLessonTypes(boolean lec, boolean prac, boolean lab) {
        List<LessonType> types = new ArrayList<>();
        if (lec) types.add(LessonType.LECTURE);
        if (prac) types.add(LessonType.PRACTICE);
        if (lab) types.add(LessonType.LAB);
        if (types.isEmpty()) types.add(LessonType.PRACTICE);
        return types;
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
        Runnable reload = () -> reloadSubjectsTable(model);
        reload.run();

        JButton addBtn = new JButton("+ Добавить нагрузку");
        addBtn.addActionListener(e -> openSubjectEditorDialog(null, reload));

        JButton editBtn = new JButton(BTN_EDIT);
        editBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) openSubjectEditorDialog(context.getSubjects().get(row), reload);
        });

        JButton delBtn = new JButton(BTN_DELETE);
        delBtn.addActionListener(e -> {
            int row = table.getSelectedRow();
            if (row >= 0) {
                Subject removed = context.getSubjects().remove(row);
                context.getLessons().removeIf(l -> Objects.equals(l.getSubjectId(), removed.getId()));
                context.addLog(LOG_LOAD, "Удалена нагрузка: " + removed.getName());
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

    private void reloadSubjectsTable(DefaultTableModel model) {
        model.setRowCount(0);
        for (Subject s : context.getSubjects()) {
            StudentGroup g = findGroup(s.getGroupId());
            Teacher t = findTeacher(s.getTeacherId());
            String grpStr = g != null ? g.getName() + " (" + g.getCourse() + " к.)" + resolveSubgroupTag(s, g) : "?";
            String weekStr = formatSubjectWeekShort(s.getPreferredWeekType());
            String streamStr = (s.getStreamId() != null && !s.getStreamId().isBlank()) ? s.getStreamId() : "—";
            model.addRow(new Object[]{s.getId(), s.getName(), s.getType(), streamStr, weekStr, s.getRequiredRoomCategory(),
                    s.getTotalLessons(), s.getStartWeek() + "–" + s.getEndWeek(), grpStr, t != null ? t.getFullName() : "?"});
        }
    }

    private String formatSubjectWeekShort(WeekType wt) {
        if (wt == WeekType.UPPER) return "Верхняя";
        if (wt == WeekType.LOWER) return "Нижняя";
        return "Каждая";
    }

    private static class SubjectEditorControls {
        final JComboBox teacherBox;
        final JTextField teacherEditor;
        final JComboBox discBox;
        final JComboBox typeBox;
        final JComboBox streamBox;
        final JComboBox weekPrefBox;
        final JComboBox reqCatBox;
        final JTextField lessonsCountField;
        final JTextField startWeekField;
        final JTextField endWeekField;
        final JComboBox facBox;
        final JComboBox courseBox;
        final JComboBox groupBox;
        final JComboBox subgroupBox;
        final List filteredGroups = new ArrayList<>();
        final List filteredSubgroups = new ArrayList<>();

        @SuppressWarnings("java:S107")
        SubjectEditorControls(JComboBox teacherBox, JComboBox discBox, JComboBox typeBox,
                              JComboBox streamBox, JComboBox weekPrefBox, JComboBox reqCatBox,
                              JTextField lessonsCountField, JTextField startWeekField, JTextField endWeekField,
                              JComboBox facBox) {
            this.teacherBox = teacherBox;
            this.teacherEditor = (JTextField) teacherBox.getEditor().getEditorComponent();
            this.discBox = discBox;
            this.typeBox = typeBox;
            this.streamBox = streamBox;
            this.weekPrefBox = weekPrefBox;
            this.reqCatBox = reqCatBox;
            this.lessonsCountField = lessonsCountField;
            this.startWeekField = startWeekField;
            this.endWeekField = endWeekField;
            this.facBox = facBox;
            this.courseBox = new JComboBox<>();
            this.groupBox = new JComboBox<>();
            this.subgroupBox = new JComboBox<>();
        }
    }

    private void openSubjectEditorDialog(Subject existing, Runnable reload) {
        if (context.getGroups().isEmpty()) {
            JOptionPane.showMessageDialog(this, "Сначала добавьте хотя бы одну группу!");
            return;
        }
        List<Discipline> discList = new ArrayList<>(context.getDisciplines());
        SubjectEditorControls ui = createSubjectEditorControls(existing, discList);
        setupHierarchyCascades(existing, ui);
        JPanel form = buildSubjectEditorForm(ui);
        String dlgTitle = existing == null ? "Новая учебная нагрузка" : "Редактирование нагрузки";
        if (JOptionPane.showConfirmDialog(this, form, dlgTitle, JOptionPane.OK_CANCEL_OPTION) == JOptionPane.OK_OPTION) {
            saveSubjectFromControls(existing, ui, discList, reload);
        }
    }

    private SubjectEditorControls createSubjectEditorControls(Subject existing, List<Discipline> discList) {
        JComboBox<String> discBox = createDisciplineCombo(discList, existing);
        JComboBox<LessonType> typeBox = new JComboBox<>(LessonType.values());
        if (existing != null) typeBox.setSelectedItem(existing.getType());
        JComboBox<String> reqCatBox = new JComboBox<>(SUBJECT_CATEGORIES);
        if (existing != null) reqCatBox.setSelectedItem(existing.getRequiredRoomCategory());
        discBox.addActionListener(ev -> syncCategoryWithDiscipline(discBox, discList, reqCatBox));
        Set<String> facSet = new LinkedHashSet<>();
        for (StudentGroup g : context.getGroups()) {
            if (g.getFaculty() != null && !g.getFaculty().isBlank()) facSet.add(g.getFaculty());
        }
        return new SubjectEditorControls(
                createSearchableTeacherCombo(existing),
                discBox,
                typeBox,
                createStreamCombo(existing),
                createWeekPrefCombo(existing),
                reqCatBox,
                new JTextField(existing != null ? String.valueOf(existing.getTotalLessons()) : "16"),
                new JTextField(existing != null ? String.valueOf(existing.getStartWeek()) : "1"),
                new JTextField(existing != null ? String.valueOf(existing.getEndWeek()) : "16"),
                new JComboBox<>(facSet.toArray(new String[0]))
        );
    }

    private JComboBox<String> createDisciplineCombo(List<Discipline> discList, Subject existing) {
        JComboBox<String> discBox = new JComboBox<>();
        discBox.setEditable(true);
        for (Discipline d : discList) discBox.addItem(d.getName());
        if (existing != null) discBox.setSelectedItem(existing.getName());
        return discBox;
    }

    private JComboBox<String> createStreamCombo(Subject existing) {
        JComboBox<String> streamBox = new JComboBox<>();
        streamBox.setEditable(true);
        streamBox.addItem("");
        Set<String> existingStreams = new LinkedHashSet<>();
        for (Subject s : context.getSubjects()) {
            if (s.getStreamId() != null && !s.getStreamId().isBlank()) existingStreams.add(s.getStreamId());
        }
        for (String st : existingStreams) streamBox.addItem(st);
        streamBox.setSelectedItem(existing != null && existing.getStreamId() != null ? existing.getStreamId() : "");
        return streamBox;
    }

    private JComboBox<String> createWeekPrefCombo(Subject existing) {
        JComboBox<String> weekPrefBox = new JComboBox<>(new String[]{
                "BOTH: Каждую неделю (целая ячейка)",
                "UPPER: Верхняя неделя (делит ячейку)",
                "LOWER: Нижняя неделя (делит ячейку)"
        });
        if (existing != null) {
            if (existing.getPreferredWeekType() == WeekType.UPPER) weekPrefBox.setSelectedIndex(1);
            else if (existing.getPreferredWeekType() == WeekType.LOWER) weekPrefBox.setSelectedIndex(2);
        }
        return weekPrefBox;
    }

    private void syncCategoryWithDiscipline(JComboBox<String> discBox, List<Discipline> discList, JComboBox<String> reqCatBox) {
        Object sel = discBox.getSelectedItem();
        if (sel == null) return;
        for (Discipline d : discList) {
            if (d.getName().equalsIgnoreCase(sel.toString().trim())) {
                reqCatBox.setSelectedItem(d.getDefaultRoomCategory());
                break;
            }
        }
    }

    private JComboBox<String> createSearchableTeacherCombo(Subject existing) {
        List<Teacher> teachersList = new ArrayList<>(context.getTeachers());
        JComboBox<String> teacherBox = new JComboBox<>();
        teacherBox.setEditable(true);
        for (Teacher t : teachersList) teacherBox.addItem(t.getFullName());
        if (existing != null) {
            Teacher et = findTeacher(existing.getTeacherId());
            if (et != null) teacherBox.setSelectedItem(et.getFullName());
        } else {
            teacherBox.setSelectedItem("");
        }
        JTextField teacherEditor = (JTextField) teacherBox.getEditor().getEditorComponent();
        teacherEditor.putClientProperty("JTextField.placeholderText", "Начните вводить ФИО для поиска или введите нового...");
        teacherEditor.addKeyListener(new KeyAdapter() {
            @Override
            public void keyReleased(KeyEvent e) {
                filterTeacherPopup(e.getKeyCode(), teacherBox, teacherEditor, teachersList);
            }
        });
        return teacherBox;
    }

    private void filterTeacherPopup(int code, JComboBox<String> teacherBox, JTextField teacherEditor, List<Teacher> teachersList) {
        if (code == KeyEvent.VK_UP || code == KeyEvent.VK_DOWN || code == KeyEvent.VK_ENTER || code == KeyEvent.VK_ESCAPE) {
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
        if (filteredModel.getSize() > 0 && !lower.isEmpty()) teacherBox.showPopup();
        else teacherBox.hidePopup();
    }

    private void setupHierarchyCascades(Subject existing, SubjectEditorControls ui) {
        Runnable updateSubgroups = () -> refreshSubgroupCombo(existing, ui);
        Runnable updateGroups = () -> {
            refreshGroupCombo(existing, ui);
            updateSubgroups.run();
        };
        Runnable updateCourses = () -> {
            refreshCourseCombo(existing, ui);
            updateGroups.run();
        };
        ui.facBox.addActionListener(ev -> updateCourses.run());
        ui.courseBox.addActionListener(ev -> updateGroups.run());
        ui.groupBox.addActionListener(ev -> updateSubgroups.run());
        ui.typeBox.addActionListener(ev -> updateSubgroups.run());
        if (existing != null) {
            StudentGroup eg = findGroup(existing.getGroupId());
            if (eg != null) ui.facBox.setSelectedItem(eg.getFaculty());
        }
        updateCourses.run();
    }

    private void refreshCourseCombo(Subject existing, SubjectEditorControls ui) {
        ui.courseBox.removeAllItems();
        String selFac = (String) ui.facBox.getSelectedItem();
        if (selFac != null) {
            Set<Integer> courses = new TreeSet<>();
            for (StudentGroup g : context.getGroups()) {
                if (Objects.equals(g.getFaculty(), selFac)) courses.add(g.getCourse());
            }
            for (Integer c : courses) ui.courseBox.addItem(c);
        }
        if (existing != null) {
            StudentGroup eg = findGroup(existing.getGroupId());
            if (eg != null) ui.courseBox.setSelectedItem(eg.getCourse());
        }
    }

    private void refreshGroupCombo(Subject existing, SubjectEditorControls ui) {
        ui.groupBox.removeAllItems();
        ui.filteredGroups.clear();
        String selFac = (String) ui.facBox.getSelectedItem();
        Integer selCourse = (Integer) ui.courseBox.getSelectedItem();
        if (selFac != null && selCourse != null) {
            for (StudentGroup g : context.getGroups()) {
                if (Objects.equals(g.getFaculty(), selFac) && g.getCourse() == selCourse) {
                    ui.filteredGroups.add(g);
                    ui.groupBox.addItem(g.getName() + " (" + g.getTotalStudents() + " студ.)");
                }
            }
        }
        if (existing != null) {
            for (int i = 0; i < ui.filteredGroups.size(); i++) {
                if (Objects.equals(ui.filteredGroups.get(i).getId(), existing.getGroupId())) {
                    ui.groupBox.setSelectedIndex(i);
                    break;
                }
            }
        }
    }

    private void refreshSubgroupCombo(Subject existing, SubjectEditorControls ui) {
        ui.subgroupBox.removeAllItems();
        ui.filteredSubgroups.clear();
        ui.subgroupBox.addItem("Вся группа целиком");
        int gIdx = ui.groupBox.getSelectedIndex();
        if (gIdx >= 0 && gIdx < ui.filteredGroups.size()) {
            for (Subgroup sg : ui.filteredGroups.get(gIdx).getSubgroups()) {
                ui.filteredSubgroups.add(sg);
                ui.subgroupBox.addItem(sg.getName() + " (" + sg.getStudentCount() + " чел.)");
            }
        }
        if (selectExistingSubgroup(existing, ui)) {
            return;
        }
        boolean isLabWithSubgroups = ui.typeBox.getSelectedItem() == LessonType.LAB && ui.subgroupBox.getItemCount() > 1;
        ui.subgroupBox.setSelectedIndex(isLabWithSubgroups ? 1 : 0);
    }

    private boolean selectExistingSubgroup(Subject existing, SubjectEditorControls ui) {
        if (existing == null || existing.getSubgroupId() == null) {
            return false;
        }
        for (int i = 0; i < ui.filteredSubgroups.size(); i++) {
            if (Objects.equals(ui.filteredSubgroups.get(i).getId(), existing.getSubgroupId())) {
                ui.subgroupBox.setSelectedIndex(i + 1);
                return true;
            }
        }
        return false;
    }

    private JPanel buildSubjectEditorForm(SubjectEditorControls ui) {
        JPanel form = new JPanel(new GridLayout(13, 2, 6, 6));
        form.add(new JLabel("Преподаватель (поиск или ввод):")); form.add(ui.teacherBox);
        form.add(new JLabel("Дисциплина (из справочника):")); form.add(ui.discBox);
        form.add(new JLabel("Тип занятия:")); form.add(ui.typeBox);
        form.add(new JLabel("Код потока (для совместных лекций):")); form.add(ui.streamBox);
        form.add(new JLabel("Неделя проведения:")); form.add(ui.weekPrefBox);
        form.add(new JLabel("Требуемая категория ауд.:")); form.add(ui.reqCatBox);
        form.add(new JLabel("Всего пар за семестр:")); form.add(ui.lessonsCountField);
        form.add(new JLabel("Начальная неделя (1..16):")); form.add(ui.startWeekField);
        form.add(new JLabel("Конечная неделя (1..16):")); form.add(ui.endWeekField);
        form.add(new JLabel("1. Факультет:")); form.add(ui.facBox);
        form.add(new JLabel("2. Курс:")); form.add(ui.courseBox);
        form.add(new JLabel("3. Группа:")); form.add(ui.groupBox);
        form.add(new JLabel("4. Подгруппа:")); form.add(ui.subgroupBox);
        return form;
    }

    private void saveSubjectFromControls(Subject existing, SubjectEditorControls ui, List<Discipline> discList, Runnable reload) {
        String teacherName = ui.teacherEditor.getText().trim();
        String subjName = ui.discBox.getSelectedItem() != null ? ui.discBox.getSelectedItem().toString().trim() : "";
        int gIdx = ui.groupBox.getSelectedIndex();
        if (teacherName.isBlank() || subjName.isBlank() || gIdx < 0) {
            JOptionPane.showMessageDialog(this, "Заполните преподавателя, дисциплину и группу!");
            return;
        }
        String tId = resolveOrCreateTeacherId(teacherName);
        String reqCat = (String) ui.reqCatBox.getSelectedItem();
        String discId = resolveOrCreateDisciplineId(subjName, discList, reqCat);
        String gId = ui.filteredGroups.get(gIdx).getId();
        int sgIdx = ui.subgroupBox.getSelectedIndex();
        String sgId = (sgIdx > 0 && sgIdx - 1 < ui.filteredSubgroups.size()) ? ui.filteredSubgroups.get(sgIdx - 1).getId() : null;
        WeekType prefWt = WeekType.valueOf(ui.weekPrefBox.getSelectedItem().toString().split(":")[0]);
        String streamCode = ui.streamBox.getSelectedItem() != null ? ui.streamBox.getSelectedItem().toString().trim() : "";
        Subject data = new Subject(
                existing != null ? existing.getId() : "s" + System.currentTimeMillis(),
                discId, subjName, (LessonType) ui.typeBox.getSelectedItem(), reqCat, prefWt,
                Integer.parseInt(ui.lessonsCountField.getText().trim()),
                Integer.parseInt(ui.startWeekField.getText().trim()),
                Integer.parseInt(ui.endWeekField.getText().trim()),
                tId, gId, sgId, streamCode
        );
        if (existing == null) {
            context.getSubjects().add(data);
            context.addLog(LOG_LOAD, "Добавлена нагрузка: " + subjName + " (" + teacherName + ")"
                    + (streamCode.isEmpty() ? "" : " [поток " + streamCode + "]"));
        } else {
            copySubjectFields(existing, data);
            context.addLog(LOG_LOAD, "Изменена нагрузка: " + subjName);
        }
        reload.run();
        refreshGrid();
    }

    private void copySubjectFields(Subject target, Subject source) {
        target.setDisciplineId(source.getDisciplineId());
        target.setName(source.getName());
        target.setType(source.getType());
        target.setRequiredRoomCategory(source.getRequiredRoomCategory());
        target.setPreferredWeekType(source.getPreferredWeekType());
        target.setTotalLessons(source.getTotalLessons());
        target.setStartWeek(source.getStartWeek());
        target.setEndWeek(source.getEndWeek());
        target.setTeacherId(source.getTeacherId());
        target.setGroupId(source.getGroupId());
        target.setSubgroupId(source.getSubgroupId());
        target.setStreamId(source.getStreamId());
    }

    private String resolveOrCreateTeacherId(String teacherName) {
        for (Teacher t : context.getTeachers()) {
            if (t.getFullName().equalsIgnoreCase(teacherName)) return t.getId();
        }
        String tId = "t" + System.currentTimeMillis();
        context.getTeachers().add(new Teacher(tId, teacherName, false, new HashMap<>()));
        context.addLog(LOG_TEACHERS, "Автоматически добавлен преподаватель: " + teacherName);
        updateFilterBoxes();
        return tId;
    }

    private String resolveOrCreateDisciplineId(String subjName, List<Discipline> discList, String reqCat) {
        for (Discipline d : discList) {
            if (d.getName().equalsIgnoreCase(subjName)) return d.getId();
        }
        String discId = "d" + System.currentTimeMillis();
        context.getDisciplines().add(new Discipline(discId, subjName, subjName, reqCat));
        return discId;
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
            context.addLog(LOG_SYSTEM, "Журнал действий очищен пользователем");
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

        String[] densities = {"Компактная (как печатный лист)", CAT_STD, "Просторная (воздушная)"};
        JComboBox<String> densityCombo = new JComboBox<>(densities);
        densityCombo.setSelectedIndex(1);
        densityCombo.addActionListener(e -> {
            gridGap = resolveGridGapByIndex(densityCombo.getSelectedIndex());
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
                context.addLog(LOG_SETTINGS, "Изменён заголовок университета: " + universityTitle);
            }
        });

        JCheckBox satCheck = new JCheckBox("Разрешить занятия в субботу (6-й учебный день)", settings.isSaturdayEnabled());
        satCheck.addActionListener(e -> {
            settings.setSaturdayEnabled(satCheck.isSelected());
            context.addLog(LOG_SETTINGS, "Суббота " + (satCheck.isSelected() ? "включена" : "отключена"));
            refreshGrid();
        });

        int r = 0;
        addFormRow(form, gbc, r++, "Плотность ячеек сетки:", densityCombo);
        JPanel titlePanel = new JPanel(new FlowLayout(FlowLayout.LEFT, 4, 0));
        titlePanel.add(univField);
        titlePanel.add(applyTitleBtn);
        addFormRow(form, gbc, r++, "Заголовок университета в шапке:", titlePanel);
        gbc.gridx = 0;
        gbc.gridy = r++;
        gbc.gridwidth = 2;
        form.add(roundCheck, gbc);
        gbc.gridy = r;
        form.add(satCheck, gbc);
        wrapper.add(form, BorderLayout.NORTH);
        return wrapper;
    }

    private int resolveGridGapByIndex(int idx) {
        if (idx == 0) return 1;
        if (idx == 1) return 4;
        return 10;
    }

    private void addFormRow(JPanel panel, GridBagConstraints gbc, int row, String labelText, Component comp) {
        gbc.gridwidth = 1;
        gbc.gridx = 0;
        gbc.gridy = row;
        JLabel lbl = new JLabel(labelText);
        lbl.setFont(new Font(FONT_NAME, Font.BOLD,  CURRENT_FONT_SIZE));
        panel.add(lbl, gbc);
        gbc.gridx = 1;
        panel.add(comp, gbc);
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
}
