package com.university.schedule.export;

import com.lowagie.text.*;
import com.lowagie.text.pdf.*;
import com.university.schedule.model.*;

import java.io.File;
import java.io.FileOutputStream;
import java.util.List;

public class PdfExporter {
    public void export(ScheduleContext ctx, GlobalSettings settings, File file) throws Exception {
        exportFiltered(ctx, settings, ctx.getLessons(), "Сводное расписание университета", file);
    }

    public void exportFiltered(ScheduleContext ctx, GlobalSettings settings, List<Lesson> lessonsToExport, String title, File file) throws Exception {
        Document doc = new Document(PageSize.A4.rotate()); //беем лист а4 и переворачиваем его в альбомный вариант
        PdfWriter.getInstance(doc, new FileOutputStream(file)); //связываем виртуальный документ с выходным файлом на диске
        doc.open(); //открываем документ для записи до вызова опен записывать ничего нельзя

        BaseFont bf = loadCyrillicFont();
        Font titleFont = new Font(bf, 14, Font.BOLD);
        Font cellFont = new Font(bf, 9, Font.NORMAL);

        doc.add(new Paragraph(title + "\n\n", titleFont));

        int maxDays = settings.isSaturdayEnabled() ? 6 : 5;
        PdfPTable table = new PdfPTable(maxDays + 1); //создаем таблицу с жестким числом столбцов 
        table.setWidthPercentage(100); //растягиваем таблицу на 100 проц ширины листа 

        String[] days = {"Пара", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
        for (int c = 0; c <= maxDays; c++) {
            table.addCell(new PdfPCell(new Phrase(days[c], cellFont)));
        }

        for (int num = 1; num <= settings.getMaxLessonsPerDay(); num++) {
            String time = settings.getBellSchedule().getOrDefault(num, "");
            table.addCell(new PdfPCell(new Phrase(num + " пара\n" + time, cellFont)));

            for (int day = 1; day <= maxDays; day++) {
                StringBuilder sb = new StringBuilder();
                for (Lesson l : lessonsToExport) {
                    if (l.getDayOfWeek() == day && l.getLessonNumber() == num) {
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
                        String weekTag = l.getWeekType() == WeekType.BOTH ? "" : (l.getWeekType() == WeekType.UPPER ? "[Верх] " : "[Низ] ");
                        sb.append(weekTag).append(subjName).append(" (").append(groupInfo).append(", а.").append(roomNum).append(")\n");
                    }
                }
                table.addCell(new PdfPCell(new Phrase(sb.toString().trim(), cellFont)));
            }
        }

        doc.add(table);
        doc.close();
    }
//работа с кодировкой что-то на этом 
    private BaseFont loadCyrillicFont() throws Exception { 
        String[] candidates = {
                "C:\\Windows\\Fonts\\arial.ttf",
                "/System/Library/Fonts/Supplemental/Arial.ttf",
                "/Library/Fonts/Arial.ttf",
                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
        };
        for (String path : candidates) {
            if (new File(path).exists()) {
                return BaseFont.createFont(path, BaseFont.IDENTITY_H, BaseFont.EMBEDDED);
            }
        }
        return BaseFont.createFont(BaseFont.HELVETICA, BaseFont.CP1252, BaseFont.NOT_EMBEDDED);
    }
}
