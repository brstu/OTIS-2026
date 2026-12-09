package com.university.schedule.export;

import com.university.schedule.model.*;
import org.apache.poi.ss.usermodel.*;
import org.apache.poi.xssf.usermodel.XSSFWorkbook; //импортируем класс для работы с современным форматом

import java.io.File;
import java.io.FileOutputStream;
import java.util.List;

public class ExcelExporter {
    public void export(ScheduleContext ctx, GlobalSettings settings, File file) throws Exception {
        exportFiltered(ctx, settings, ctx.getLessons(), "Сводное расписание университета", file);
    }

    public void exportFiltered(ScheduleContext ctx, GlobalSettings settings, List<Lesson> lessonsToExport, String title, File file) throws Exception {
        try (Workbook wb = new XSSFWorkbook()) { //создаем пустоф файл 
            Sheet sheet = wb.createSheet("Расписание"); //добавляем в книгу первую вкладку с расписанеим

            Row titleRow = sheet.createRow(0); //создаем самую верхнюю строку
            titleRow.createCell(0).setCellValue(title);

            String[] days = {"Пара / Время", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
            int maxDays = settings.isSaturdayEnabled() ? 6 : 5; //тернарный оператор, если суббота включена в настройки, то 6 столбцов иначе 5

            Row header = sheet.createRow(1); //создаем вторую строку  заполянем шапку названиями дней недели 
            for (int c = 0; c <= maxDays; c++) {
                header.createCell(c).setCellValue(days[c]);
            }

            for (int num = 1; num <= settings.getMaxLessonsPerDay(); num++) { //для первой пары создаем строку с индексом 2
                Row row = sheet.createRow(num + 1);
                String time = settings.getBellSchedule().getOrDefault(num, ""); 
                row.createCell(0).setCellValue(num + " пара (" + time + ")");

                for (int day = 1; day <= maxDays; day++) {
                    StringBuilder cellText = new StringBuilder();
                    for (Lesson l : lessonsToExport) {
                        if (l.getDayOfWeek() == day && l.getLessonNumber() == num) {
                            //сборкипо верхним и нижним неделям
                            Subject subj = ctx.getSubjects().stream().filter(s -> s.getId().equals(l.getSubjectId())).findFirst().orElse(null);
                            String subjName = subj != null ? subj.getName() : "Предмет";
                            String groupInfo = "";
                            if (subj != null) {
                                StudentGroup grp = ctx.getGroups().stream().filter(g -> g.getId().equals(subj.getGroupId())).findFirst().orElse(null);
                                if (grp != null) {
                                    groupInfo = grp.getName();
                                    if (subj.getSubgroupId() != null) {
                                        String sgName = grp.getSubgroups().stream()
                                                .filter(sg -> sg.getId().equals(subj.getSubgroupId()))
                                                .map(Subgroup::getName).findFirst().orElse("");
                                        if (!sgName.isEmpty()) groupInfo += " [" + sgName + "]";
                                    }
                                }
                            }
                            String roomNum = settings.getRooms().stream()
                                    .filter(r -> r.getId().equals(l.getRoomId()))
                                    .map(Room::getNumber).findFirst().orElse("?");
                            String weekTag = l.getWeekType() == WeekType.BOTH ? "" : (l.getWeekType() == WeekType.UPPER ? "[Верх. нед.] " : "[Нижн. нед.] ");
                            cellText.append(weekTag).append(subjName) 
                                    .append(" — ").append(groupInfo)
                                    .append(" (а.").append(roomNum).append(")\n");
                        }
                    }
                    row.createCell(day).setCellValue(cellText.toString().trim()); //превращаем буфер в обычную строку и обрезаем лишний перенос строки в конце ячейки
                }
            }

            for (int c = 0; c <= maxDays; c++) sheet.autoSizeColumn(c); //автоматический подбор ширины
            try (FileOutputStream fos = new FileOutputStream(file)) {
                wb.write(fos); //записываем сформированную книгу из оперативной памяти в реальный файл
            }
        }
    }
}
