package com.mycompany.fuerzas_gravitacionales;

import java.awt.*;
import java.util.ArrayList;
import javax.swing.*;

public class FuerzasGravitacionalesSimulacion extends JPanel {
    
    static final double G = 6.67428e-11;      
    static final double MASA_TIERRA = 1.9890e30;
    
    static final double UA = 1.496e11;            // 1 UA en metros
    static final double SCALE = 200.0 / UA;       // Escala para visualización
    
    double x = UA;           // Posición inicial de la Tierra en X (m)
    double y = 0;            // Posición inicial en y
    double vx = 0;           // Velocidad inicial en x
    double vy = 29.783e3;    // Velocidad inicial en Y (m/s)
    
    double dt = 3600 * 24;              // 1 día en segs
    double T_total = 3.154e7;           //1 año en segs
    int N_pasos = (int)(T_total / dt);  // Número de iteraciones
    
    ArrayList<Double> posX = new ArrayList<>();
    ArrayList<Double> posY = new ArrayList<>();
    
    int pasoActual = 0;

    public static void main(String[] args) {
        JFrame frame = new JFrame("Simulación Tierra-Sol");
        FuerzasGravitacionalesSimulacion panel = new FuerzasGravitacionalesSimulacion();
        panel.setPreferredSize(new Dimension(700, 700));
       
        
        frame.setLayout(new BorderLayout());
        frame.add(panel, BorderLayout.CENTER);
        frame.pack();
        frame.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        frame.setLocationRelativeTo(null);
        frame.setVisible(true);
        
        panel.iniciar();
    }
    
    Timer timer;
    
    void iniciar() {
        x = UA;
        y = 0;
        vx = 0;
        vy = 29.783e3;
        pasoActual = 0;
        posX.clear();
        posY.clear();
        
        if (timer != null) timer.stop();
        
        timer = new Timer(1000, e -> {
            if (pasoActual < N_pasos) {
                pasoEuler();
                pasoActual++;
                repaint();
            }
        });
        timer.start();
        repaint();
    }

    double[] calcular_aceleracion(double x, double y) {
        double r = Math.sqrt(x * x + y * y);    // Distancia entre Tierra y Sol
        double a_mag = -G * MASA_TIERRA / (r * r);    // Magnitud de la aceleración
        
        double ax = a_mag * (x / r);
        double ay = a_mag * (y / r);
        
        return new double[]{ax, ay};
    }

    void pasoEuler() {
        double[] a = calcular_aceleracion(x, y);
        double ax = a[0];
        double ay = a[1];

        // Actualiza velocidades
        vx = vx + ax * dt;
        vy = vy + ay * dt;

        // Actualiza posiciones
        x = x + vx * dt;
        y = y + vy * dt;

        posX.add(x);
        posY.add(y);
    }
    
    @Override
    protected void paintComponent(Graphics g) {
        super.paintComponent(g);
        Graphics2D g2 = (Graphics2D) g;
        g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        
        int cx = getWidth() / 2;
        int cy = getHeight() / 2;
        
        g2.setColor(Color.BLACK);
        g2.fillRect(0, 0, getWidth(), getHeight());

        g2.setColor(Color.YELLOW);
        g2.fillOval(cx - 25, cy - 25, 50, 50);
        g2.setColor(Color.ORANGE);
        g2.drawOval(cx - 25, cy - 25, 50, 50);

        if (posX.size() > 1) {
            g2.setColor(new Color(100, 200, 255, 150));
            g2.setStroke(new BasicStroke(2));
            for (int i = 1; i < posX.size(); i++) {
                int x1 = (int)(posX.get(i-1) * SCALE) + cx;
                int y1 = (int)(posY.get(i-1) * SCALE) + cy;
                int x2 = (int)(posX.get(i) * SCALE) + cx;
                int y2 = (int)(posY.get(i) * SCALE) + cy;
                g2.drawLine(x1, y1, x2, y2);
            }
        }

        if (!posX.isEmpty()) {
            int tx = (int)(posX.get(posX.size() - 1) * SCALE) + cx;
            int ty = (int)(posY.get(posY.size() - 1) * SCALE) + cy;
            g2.setColor(Color.CYAN);
            g2.fillOval(tx - 12, ty - 12, 24, 24);
            g2.setColor(Color.BLUE);
            g2.drawOval(tx - 12, ty - 12, 24, 24);
        }
        
        g2.setColor(Color.WHITE);
        g2.setFont(new Font("Monospaced", Font.BOLD, 14));
        g2.drawString("Día: " + pasoActual + " / " + N_pasos, 20, 45);
        g2.drawString("Año: " + String.format("%.2f", pasoActual / 365.0), 20, 65);
        
    }
}