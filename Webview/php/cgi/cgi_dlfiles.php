<?php
	error_reporting(0);
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{

		case "only_move_data":
			$ret = ppython("dlfiles::only_move_data");
			echo $ret;
			break;

		case "verify_data":
			$ret = ppython("dlfiles::verify_data");
			echo $ret;
			break;

		case "clear_config":
			$ret = ppython("dlfiles::clear_config");
			echo $ret;
			break;

		case "btn_activate":
			$ret = ppython("dlfiles::btn_activate");
			echo $ret;
			break;

		case "btn_activatex":
			$ret = ppython("dlfiles::btn_activatex");
			echo $ret;
			break;

		case "btn_copy":
			$ret = ppython("dlfiles::btn_copy");
			echo $ret;
			break;

		case "btn_module_sn":
			$ret = ppython("dlfiles::btn_module_sn");
			echo $ret;
			break;

		case "btn_export_module_config_file":
			$mod_sn 		 = $_GET['mod_sn'];
			$ret = ppython("dlfiles::btn_export_module_config_file", $mod_sn);
			echo $ret;
			break;

		case "btn_export_nvr_file":
			$ret = ppython("dlfiles::btn_export_nvr_file");
			echo $ret;
			break;


		// export event log
		case "btn_eventlog_show":
			$num 		 = $_GET['num'];
			$ret = ppython("dlfiles::btn_eventlog_show", $num);
			echo $ret;
			break;

		case "btn_eventlog_erase":
			$ret = ppython("dlfiles::btn_eventlog_erase");
			echo $ret;
			break;
			
		case "btn_level_set":
			$level 		 = $_GET['level'];
			$ret = ppython("dlfiles::btn_level_set", $level);
			echo $ret;
			break;

		case "btn_level_get":
			$ret = ppython("dlfiles::btn_level_get");
			echo $ret;
			break;
			

		case "btn_enable_set":
			$enable 		 = $_GET['enable'];
			$ret = ppython("dlfiles::btn_enable_set", $enable);
			echo $ret;
			break;

		case "btn_enable_get":
			$ret = ppython("dlfiles::btn_enable_get");
			echo $ret;
			break;
			


		case "set_dldsp":
			$fileName = $_FILES['binfile']['name'];
			$fileSize = ($_FILES["binfile"]["size"] / 1024) . " Kb";
			$fileType=  $_FILES["binfile"]["type"];
			
			if ($_FILES["binfile"]["type"] == "application/octet-stream")
			{
				if ($_FILES["binfile"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["binfile"]["error"];
				}
				else
				{
					if (file_exists("../../" . $_FILES["binfile"]["name"]))
					{
						echo $fileName . " already exists. ";
					}
					else
					{
						move_uploaded_file($_FILES["binfile"]["tmp_name"],
						"../../" . $_FILES["binfile"]["name"]);
						//echo "Stored in: /" . $fileName . "," . $fileSize . "," . $fileType;
						$binfilepath = "../" . $fileName;
						$ret = ppython("dlfiles::set_dldsp", $binfilepath);
						echo $ret;
					}
				}
			}
			else
			{
				echo "Invalid file";
			}
			break;

	case "set_package":
			$prod_type 		= $_GET['prod_type'];
			$prod_version 	= $_GET['prod_version'];

			$bin_fw_file_flag = 0;
			$bin_fpga_file_flag = 0;
			$bin_dsp_file_flag = 0;
			$up_files = '';

			$bin_fpga_Name = $_FILES['bin_fpga_file']['name'];
			$bin_fpga_Size = ($_FILES["bin_fpga_file"]["size"] / 1024) . " Kb";
			$bin_fpga_Type=  $_FILES["bin_fpga_file"]["type"];
			if ($_FILES["bin_fpga_file"]["type"] == "application/octet-stream")
			{
				if ($_FILES["bin_fpga_file"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["bin_fpga_file"]["error"];
				}
				else
				{
					move_uploaded_file($_FILES["bin_fpga_file"]["tmp_name"],
					"../../FPGA");
					//$bin_fpga_filepath = "../" . $bin_fpga_Name;
					//$ret = ppython("dlfiles::set_package", $bin_fpga_Name);
					//echo $prod_type. "/" . $prod_version . $ret;
					$up_files = $up_files . 'FPGA' . ',';
				}
			}
			else
			{
				;//echo " ";
			}

			$bin_dsp_Name = $_FILES['bin_dsp_file']['name'];
			$bin_dsp_Size = ($_FILES["bin_dsp_file"]["size"] / 1024) . " Kb";
			$bin_dsp_Type=  $_FILES["bin_dsp_file"]["type"];
			if ($_FILES["bin_dsp_file"]["type"] == "application/octet-stream")
			{
				if ($_FILES["bin_dsp_file"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["bin_dsp_file"]["error"];
				}
				else
				{
					move_uploaded_file($_FILES["bin_dsp_file"]["tmp_name"],
					"../../DSP");
					//$bin_dsp_filepath = "../" . $bin_dsp_Name;
					//$ret = ppython("dlfiles::set_package", $bin_dsp_Name);
					//echo $ret;
					$up_files = $up_files . 'DSP' . ',';
				}
			}
			else
			{
				;//echo " ";
			}


			$bin_fw_Name = $_FILES['bin_fw_file']['name'];
			$bin_fw_Size = ($_FILES["bin_fw_file"]["size"] / 1024) . " Kb";
			$bin_fw_Type=  $_FILES["bin_fw_file"]["type"];
			if ($_FILES["bin_fw_file"]["type"] == "application/octet-stream")
			{
				if ($_FILES["bin_fw_file"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["bin_fw_file"]["error"];
				}
				else
				{
					move_uploaded_file($_FILES["bin_fw_file"]["tmp_name"],
					"../../FW");
					//$bin_fw_filepath = "../" . $bin_fw_Name;
					//$ret = ppython("dlfiles::set_package", $bin_fw_Name);
					//echo $ret;
					$up_files = $up_files . 'FW' . ',';
				}
			}
			else
			{
				;//echo " ";
			}
			echo $up_files;
			break;

		case "merge_files":
			$up_files = $_GET['up_files'];
			$prod_type = $_GET['prod_type'];
			$prod_version = $_GET['prod_version'];
			$ret = ppython("dlfiles::merge_files", $up_files, $prod_type, $prod_version);
			echo $ret;
			break;


		case "set_dlfiles":
			$file_type 		= $_GET['file_type'];
			$write_mode 	= $_GET['write_mode'];
			$dwld_start_address 	= $_GET['dwld_start_address'];
			$fileName = $_FILES['dlfile']['name'];
			$fileSize = ($_FILES["dlfile"]["size"] / 1024) . " Kb";
			$fileType=  $_FILES["dlfile"]["type"];

			// if ($_FILES["dlfile"]["type"] == "application/octet-stream")
			// {
				if ($_FILES["dlfile"]["error"] > 0)
				{
					echo "Return Code xxxx: " . $_FILES["dlfile"]["error"];
				}
				else
				{
					// if (file_exists("../../" . $_FILES["dlfile"]["name"]))
					// {
					// 	echo $fileName . " already exists. ";
					// }
					// else
					// {
						move_uploaded_file($_FILES["dlfile"]["tmp_name"],
						"../../" . $_FILES["dlfile"]["name"]);

						//echo "Stored in: /" . $fileName . "," . $fileSize . "," . $fileType;
						try {
							$dlfilespath = "../" . $fileName;
							$ret = ppython("dlfiles::set_dlfiles", $file_type, $dlfilespath, $write_mode, $dwld_start_address);
							echo $ret;
						} catch (Exception $e) {
							echo $e->getMessage();
						}
					//}

				}
			// }
			// else
			// {
			// 	;//echo " ";
			// }


			break;
		
		
		default:
			echo "null";
	}

?>