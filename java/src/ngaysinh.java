import java.util.Calendar;
import java.util.Scanner;

public class ngaysinh {
    public static void main(String[] args) {
        Scanner sc = new Scanner(System.in);
        int year, month, day, tuoi;
        System.out.print("Mời nhập năm: ");
        year = sc.nextInt();
        System.out.print("Mời nhập tháng: ");
        month = sc.nextInt();
        System.out.print("Mời nhập ngày: ");
        day = sc.nextInt();
        System.out.print("Mời nhập tuổi: ");
        tuoi = sc.nextInt();

        Calendar birtday = Calendar.getInstance();
        birtday.set(year, (month - 1), day);
        int namsinh = birtday.get(Calendar.YEAR);
        int thangsinh = birtday.get(Calendar.MONTH);
        int ngaysinh = birtday.getActualMaximum(Calendar.DAY_OF_MONTH);
        System.out.println("Ngày tháng năm sinh: " + ngaysinh +"/"+
                                                     (thangsinh+1)+"/"+
                                                     namsinh);

        //tính tuổi
        Calendar now = Calendar.getInstance();
        int namHientai = now.get(Calendar.YEAR);
        tuoi = namHientai - namsinh;
        System.out.println(tuoi + " tuổi");

        try {
            System.out.print("Mời nhập tháng: ");
            month = sc.nextInt();
            System.out.print("Mời nhập ngày: ");
            day = sc.nextInt();
        }
        catch (Exception ex){
            System.out.println("Bạn đã nhập sai ngày hoặc tháng hoặc năm");
            ex.printStackTrace();
        }
        finally {
            System.out.println("Lệnh vẫn thực thi, kể cả lỗi.");
        }
    }
}
