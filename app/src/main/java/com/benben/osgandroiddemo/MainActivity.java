package com.benben.osgandroiddemo;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.content.ContextCompat;

import android.Manifest;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.Spinner;
import android.widget.Toast;

import com.benben.osgnativelib.OsgView;

public class MainActivity extends AppCompatActivity {

    private static final int REQ_STORAGE = 1001;

    /**
     * 机型名称（下标与 native 端 buildPartScene 的 modelId 一致）：
     * 0 装载机、1 挖掘机、2 平地机、3 推土机、4 压路机、5 GNSS 天线。
     */
    private static final String[] MODEL_NAMES = {
            "装载机", "挖掘机", "平地机", "推土机", "压路机", "GNSS天线"
    };

    /**
     * 各机型下的部件名称（下标与 native 端 buildPartScene 的 partId 一致）。
     */
    private static final String[][] PART_NAMES = {
            // 装载机
            {"车身", "大臂", "摇臂", "拉杆", "铲斗"},
            // 挖掘机
            {"车身", "大臂", "小臂", "液压手腕", "倾斜手腕", "铲斗", "整机预览"},
            // 平地机
            {"车身", "铲刀", "整机预览"},
            // 推土机
            {"车身", "推杆", "推土铲", "整机预览"},
            // 压路机
            {"车身", "推臂", "辊筒", "整机预览"},
            // GNSS 天线
            {"天线"},
    };

    private OsgView osgView;
    private Spinner modelSpinner;
    private Spinner partSpinner;
    private Button prevButton;
    private Button nextButton;

    private int currentModel = 0;
    private int currentPart = 0;
    /** 刷新部件下拉列表期间忽略 Spinner 的回调，避免重复切换。 */
    private boolean updatingPartList = false;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // 读取 /sdcard/Download 下的模型文件需要外部存储读权限：
        // 先申请权限，授权结果回调后再创建视图（触发 native 场景加载）。
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M
                && ContextCompat.checkSelfPermission(this,
                        Manifest.permission.READ_EXTERNAL_STORAGE)
                        != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(new String[]{Manifest.permission.READ_EXTERNAL_STORAGE},
                    REQ_STORAGE);
        } else {
            setupView();
        }
    }

    private void setupView() {
        if (osgView != null) {
            return;
        }
        setContentView(R.layout.activity_main);
        osgView = findViewById(R.id.osg_view);
        modelSpinner = findViewById(R.id.spinner_model);
        partSpinner = findViewById(R.id.spinner_part);
        prevButton = findViewById(R.id.btn_prev);
        nextButton = findViewById(R.id.btn_next);

        setupSpinners();
    }

    private void setupSpinners() {
        // 机型下拉
        ArrayAdapter<String> modelAdapter = new ArrayAdapter<>(
                this, R.layout.item_spinner, MODEL_NAMES);
        modelSpinner.setAdapter(modelAdapter);
        modelSpinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int position, long id) {
                if (position == currentModel && partSpinner.getAdapter() != null
                        && partSpinner.getAdapter().getCount() == PART_NAMES[position].length) {
                    return; // 首次布局回调等重复事件
                }
                currentModel = position;
                currentPart = 0;
                updatePartSpinner();
                applySelection();
            }

            @Override
            public void onNothingSelected(AdapterView<?> parent) {
            }
        });

        // 部件下拉
        partSpinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int position, long id) {
                if (updatingPartList) {
                    return;
                }
                currentPart = position;
                applySelection();
            }

            @Override
            public void onNothingSelected(AdapterView<?> parent) {
            }
        });

        // 上/下一个部件切换
        prevButton.setOnClickListener(v -> stepPart(-1));
        nextButton.setOnClickListener(v -> stepPart(1));

        updatePartSpinner();
        applySelection();
    }

    /** 按当前机型刷新部件下拉列表。 */
    private void updatePartSpinner() {
        updatingPartList = true;
        ArrayAdapter<String> partAdapter = new ArrayAdapter<>(
                this, R.layout.item_spinner, PART_NAMES[currentModel]);
        partSpinner.setAdapter(partAdapter);
        partSpinner.setSelection(0);
        updatingPartList = false;
    }

    /** 切换到上(+1)/下(-1)一个部件，循环切换。 */
    private void stepPart(int delta) {
        int count = PART_NAMES[currentModel].length;
        currentPart = (currentPart + delta + count) % count;
        // setSelection 会触发部件 Spinner 的 onItemSelected -> applySelection
        partSpinner.setSelection(currentPart);
        applySelection();
    }

    /** 把当前机型/部件选择通知 native 层，切换显示的部件模型。 */
    private void applySelection() {
        if (osgView != null) {
            osgView.selectModelPart(currentModel, currentPart);
        }
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, @NonNull String[] permissions,
                                           @NonNull int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == REQ_STORAGE) {
            if (grantResults.length > 0
                    && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
                setupView();
            } else {
                Toast.makeText(this, "未授予存储权限，无法读取外部模型文件",
                        Toast.LENGTH_LONG).show();
                setupView();
            }
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (osgView != null) {
            osgView.onResume();
        }
    }

    @Override
    protected void onPause() {
        if (osgView != null) {
            osgView.onPause();
        }
        super.onPause();
    }
}
